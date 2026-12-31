#include "updatesource.h"

#include <KConfig>
#include <KConfigGroup>
#include <KLazyLocalizedString>
#include <KLocalizedString>
#include <KOSRelease>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>

#include <array>
#include <memory>

using namespace Qt::StringLiterals;

namespace
{
const auto s_ostree = u"rpm-ostree"_s;
const auto s_flatpak = u"flatpak"_s;
const auto s_fwupd = u"fwupdmgr"_s;
const auto s_runtimes = u"runtimes"_s;

/** What rpm-ostree and fwupdmgr return when there is nothing new. */
constexpr int s_ostreeUnchanged = 77;
constexpr int s_fwupdNothing = 2;

bool isInstalled(const QString &program)
{
    return !QStandardPaths::findExecutable(program).isEmpty();
}

/** What the makers of the firmware write, which is a bit of HTML, as lines of plain text. */
QStringList plainLines(QString html)
{
    static const QRegularExpression item(u"<li>\\s*"_s);
    static const QRegularExpression end(u"</(p|li)>"_s);
    static const QRegularExpression tag(u"<[^>]*>"_s);
    html.replace(item, u"• "_s).replace(end, u"\n"_s).remove(tag);
    html.replace("&lt;"_L1, "<"_L1).replace("&gt;"_L1, ">"_L1).replace("&quot;"_L1, "\""_L1).replace("&apos;"_L1, "'"_L1).replace("&amp;"_L1, "&"_L1);
    QStringList lines;
    for (const QString &line : html.split(u'\n')) {
        if (const QString text = line.simplified(); !text.isEmpty()) {
            lines << text;
        }
    }
    return lines;
}

/** With --json, fwupdmgr says what went wrong in its output. */
QString firmwareError(const QByteArray &output)
{
    return QJsonDocument::fromJson(output).object()["Error"_L1].toObject()["Message"_L1].toString();
}

/** The last thing a program complained about, without its "error:". */
QString lastError(const QByteArray &output)
{
    const QStringList lines = QString::fromUtf8(output).split(u'\n', Qt::SkipEmptyParts);
    if (lines.isEmpty()) {
        return {};
    }
    static const QRegularExpression prefix(u"^\\s*error:\\s*"_s, QRegularExpression::CaseInsensitiveOption);
    return lines.last().trimmed().remove(prefix);
}
}

void UpdateSource::load()
{
    Q_EMIT finished({});
}

bool UpdateSource::isOptional() const
{
    return false;
}

void UpdateSource::installOne(const QString &id)
{
    Q_UNUSED(id)
    Q_EMIT finished({});
}

bool UpdateSource::isRestartPending() const
{
    return false;
}

const QList<UpdateSource::Item> &UpdateSource::items() const
{
    return m_items;
}

void UpdateSource::run(const QString &program, const QStringList &arguments, const Done &done, const Line &line)
{
    const auto process = new QProcess(this);
    const auto output = std::make_shared<QByteArray>();
    connect(process, &QProcess::readyReadStandardOutput, this, [process, output, line] {
        while (process->canReadLine()) {
            const QByteArray read = process->readLine();
            output->append(read);
            if (line) {
                line(QString::fromUtf8(read).trimmed());
            }
        }
    });
    connect(process, &QProcess::finished, this, [process, output, done](int exitCode, QProcess::ExitStatus status) {
        output->append(process->readAllStandardOutput());
        process->deleteLater();
        done(status == QProcess::NormalExit ? exitCode : -1, *output, lastError(process->readAllStandardError()));
    });
    connect(process, &QProcess::errorOccurred, this, [process, done](QProcess::ProcessError error) {
        // After any other error, finished() comes too.
        if (error == QProcess::FailedToStart) {
            process->deleteLater();
            done(-1, {}, process->errorString());
        }
    });
    process->start(program, arguments, QIODevice::ReadOnly);
}

OstreeSource::OstreeSource(const QString &marker, QObject *parent)
    : UpdateSource(parent)
    , m_marker(marker)
{
}

bool OstreeSource::isAvailable() const
{
    return QFile::exists(m_marker) && isInstalled(s_ostree);
}

bool OstreeSource::isRestartPending() const
{
    return m_status.restartPending;
}

QVariantList OstreeSource::versions() const
{
    return m_status.versions;
}

bool OstreeSource::isAutomatic(const QString &root)
{
    const KConfig config(root + "/etc/rpm-ostreed.conf"_L1, KConfig::SimpleConfig);
    // A link that leads nowhere when seen from outside of the system is enough.
    const QFileInfo timer(root + "/etc/systemd/system/timers.target.wants/rpm-ostreed-automatic.timer"_L1);
    return config.group(u"Daemon"_s).readEntry("AutomaticUpdatePolicy") == "stage"_L1 && (timer.exists() || timer.isSymLink());
}

OstreeSource::Status OstreeSource::parse(const QByteArray &json)
{
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    const QJsonArray deployments = root["deployments"_L1].toArray();
    Status status;
    status.valid = !deployments.isEmpty();
    status.busy = !root["transaction"_L1].isNull() && !root["transaction"_L1].isUndefined();
    if (!status.valid) {
        return status;
    }

    // The first one is what the computer starts with.
    const QJsonObject next = deployments.first().toObject();
    status.restartPending = !next["booted"_L1].toBool();
    for (const QJsonValue &value : deployments) {
        const QJsonObject deployment = value.toObject();
        const QString version = deployment["version"_L1].toString();
        status.versions.append(QVariantMap{
            {u"version"_s, version.isEmpty() ? deployment["checksum"_L1].toString().first(12) : version},
            {u"installed"_s, QDateTime::fromSecsSinceEpoch(deployment["timestamp"_L1].toInteger())},
            {u"booted"_s, deployment["booted"_L1].toBool()},
            {u"pending"_s, status.restartPending && deployment == next},
        });
    }

    const QJsonObject update = root["cached-update"_L1].toObject();
    const QString installedBase = next["base-checksum"_L1].toString(next["checksum"_L1].toString());
    // Once it is installed it is still there until the computer restarts.
    if (update.isEmpty() || (status.restartPending && update["checksum"_L1].toString() == installedBase)) {
        return status;
    }
    const auto versionOf = [](const QJsonValue &value) {
        return value.isArray() ? value.toArray().first().toString() : value.toString();
    };
    const QJsonObject diff = update["rpm-diff"_L1].toObject();
    QStringList changes;
    for (const QLatin1StringView kind : {"upgraded"_L1, "downgraded"_L1}) {
        for (const QJsonValue &value : diff[kind].toArray()) {
            const QJsonArray package = value.toArray();
            changes << u"%1  %2 → %3"_s.arg(package[1].toString(), versionOf(package[2]), versionOf(package[3]));
        }
    }
    for (const QJsonValue &value : diff["added"_L1].toArray()) {
        const QJsonArray package = value.toArray();
        changes << i18nc("@info package and version that an update adds", "%1  %2 (new)", package[1].toString(), versionOf(package[2]));
    }
    for (const QJsonValue &value : diff["removed"_L1].toArray()) {
        changes << i18nc("@info package that an update removes", "%1 (removed)", value.toArray()[1].toString());
    }
    const bool newBase = update["ref-has-new-commit"_L1].toBool();
    if (!newBase && changes.isEmpty()) {
        return status;
    }

    QStringList detail;
    if (!changes.isEmpty()) {
        detail << i18ncp("@info", "%1 package", "%1 packages", changes.size());
    }
    int fixes = 0;
    for (const QJsonValue &advisory : update["advisories"_L1].toArray()) {
        constexpr int security = 1;
        fixes += advisory.toArray()[1].toInt() == security ? 1 : 0;
    }
    if (fixes > 0) {
        detail << i18ncp("@info", "%1 security fix", "%1 security fixes", fixes);
    }
    status.items.append(Item{
        .id = u"system"_s,
        .name = newBase ? i18nc("@info operating system and version", "%1, version %2", KOSRelease().name(), update["version"_L1].toString())
                        : i18nc("@info packages that the user added to the system", "Packages added to the system"),
        .detail = detail.join(u" · "_s),
        .icon = {},
        .glyph = u"laptop"_s,
        .changes = changes,
    });
    return status;
}

void OstreeSource::readStatus(const QString &earlierError)
{
    run(s_ostree, {u"status"_s, u"--json"_s}, [this, earlierError](int, const QByteArray &output, const QString &error) {
        m_status = parse(output);
        m_items = m_status.items;
        if (m_status.busy) {
            // Such as the automatic updates: nothing else can be done until it ends.
            Q_EMIT progress(-1, i18nc("@info:status", "The system is finishing another change…"));
            QTimer::singleShot(3000, this, [this, earlierError] {
                readStatus(earlierError);
            });
            return;
        }
        Q_EMIT finished(!earlierError.isEmpty() || m_status.valid ? earlierError : error);
    });
}

void OstreeSource::load()
{
    readStatus({});
}

void OstreeSource::check()
{
    run(s_ostree, {u"upgrade"_s, u"--check"_s}, [this](int exitCode, const QByteArray &, const QString &error) {
        readStatus(exitCode == 0 || exitCode == s_ostreeUnchanged ? QString() : error);
    });
}

void OstreeSource::install()
{
    // In the order in which they happen. It only says how far it is by the name of each step.
    struct Step {
        QLatin1StringView prefix;
        double done;
        KLazyLocalizedString text;
    };
    static const auto downloading = kli18nc("@info:status", "Downloading");
    static const auto installing = kli18nc("@info:status", "Installing");
    static const std::array steps{
        Step{"Receiving"_L1, 0.05, downloading},
        Step{"Updating metadata"_L1, 0.2, downloading},
        Step{"Resolving"_L1, 0.25, downloading},
        Step{"Will download"_L1, 0.3, downloading},
        Step{"Importing packages"_L1, 0.5, installing},
        Step{"Checking out packages"_L1, 0.55, installing},
        Step{"Running"_L1, 0.65, installing},
        Step{"Generating initramfs"_L1, 0.75, installing},
        Step{"Writing"_L1, 0.85, installing},
        Step{"Staging"_L1, 0.95, installing},
    };
    const auto furthest = std::make_shared<double>(0);
    Q_EMIT progress(0, downloading.toString(), u"system"_s);
    const auto follow = [this, furthest](const QString &line) {
        for (const Step &step : steps) {
            if (line.startsWith(step.prefix) && step.done > *furthest) {
                *furthest = step.done;
                Q_EMIT progress(step.done, step.text.toString(), u"system"_s);
            }
        }
    };
    run(
        s_ostree,
        {u"upgrade"_s},
        [this](int exitCode, const QByteArray &, const QString &error) {
            readStatus(exitCode == 0 ? QString() : error);
        },
        follow);
}

bool FlatpakSource::isAvailable() const
{
    return isInstalled(s_flatpak);
}

void FlatpakSource::check()
{
    list({});
}

void FlatpakSource::list(const QString &earlierError)
{
    const QStringList arguments{u"remote-ls"_s, u"--updates"_s, u"--columns=name,application,version,branch,ref,download-size,origin,commit"_s};
    run(s_flatpak, arguments, [this, earlierError](int exitCode, const QByteArray &output, const QString &error) {
        QList<QStringList> updates;
        QStringList references;
        for (const QString &line : QString::fromUtf8(output).split(u'\n', Qt::SkipEmptyParts)) {
            const QStringList fields = line.split(u'\t');
            if (fields.size() == 8) {
                updates << fields;
                references << fields[4];
            }
        }
        const auto finish = [this, earlierError, exitCode, error](const QList<QStringList> &updates) {
            setUpdates(updates);
            // It fails if just one of its repositories does, although it lists the others.
            Q_EMIT finished(!earlierError.isEmpty() || exitCode == 0 || !m_items.isEmpty() ? earlierError : error);
        };
        if (updates.isEmpty()) {
            finish({});
            return;
        }
        // The same one can be installed twice: for the user and for the whole system.
        const auto script =
            uR"(export LC_ALL=C
            for ref; do
                flatpak info --user "$ref"
                flatpak info --system "$ref"
            done 2>/dev/null)"_s;
        run(u"/bin/sh"_s, QStringList{u"-c"_s, script, u"sh"_s} + references, [updates, finish](int, const QByteArray &output, const QString &) {
            finish(withoutInstalled(updates, output));
        });
    });
}

QList<QStringList> FlatpakSource::withoutInstalled(QList<QStringList> updates, const QByteArray &info)
{
    // Repositories of container images, such as Fedora's, know each version by an id that is not that of
    // the installed commit but its "Alt-id". As of 1.18.6, "remote-ls --updates" does not look at it and
    // lists everything that comes from them, forever; "flatpak update" does, and installs nothing.
    struct Installed {
        QString reference;
        QString origin;
        QString alternative;
    };
    QList<Installed> all;
    for (const QString &line : QString::fromUtf8(info).split(u'\n')) {
        const QString key = line.section(u':', 0, 0).trimmed();
        const QString value = line.section(u':', 1).trimmed();
        if (key == "Ref"_L1) {
            all.append({.reference = value, .origin = {}, .alternative = {}});
        } else if (!all.isEmpty() && key == "Origin"_L1) {
            all.last().origin = value;
        } else if (!all.isEmpty() && key == "Alt-id"_L1) {
            all.last().alternative = value;
        }
    }
    updates.removeIf([&all](const QStringList &update) {
        const QString &reference = update[4];
        const QString &origin = update[6];
        const QString &commit = update[7]; // only its beginning
        int upToDate = 0;
        int outdated = 0;
        for (const Installed &one : std::as_const(all)) {
            if (one.reference == reference && one.origin == origin) {
                ++(!commit.isEmpty() && one.alternative.startsWith(commit) ? upToDate : outdated);
            }
        }
        return upToDate > 0 && outdated == 0;
    });
    return updates;
}

void FlatpakSource::setUpdates(const QList<QStringList> &updates)
{
    m_items.clear();
    m_references.clear();
    Item runtimes{.id = s_runtimes,
                  .name = i18nc("@info what several apps share", "Components that apps use"),
                  .detail = {},
                  .icon = {},
                  .glyph = u"cube"_s,
                  .changes = {}};
    for (const QStringList &fields : updates) {
        const QString version = fields[2].isEmpty() ? fields[3] : fields[2];
        const QString &reference = fields[4];
        if (reference.startsWith("runtime/"_L1)) {
            runtimes.changes << u"%1  %2"_s.arg(fields[0], version);
            m_references.append({reference, s_runtimes});
            continue;
        }
        m_references.append({reference, fields[1]});
        m_items.append(Item{
            .id = fields[1],
            .name = fields[0],
            .detail = i18nc("@info version and size of an update", "Version %1 · %2", version, fields[5]),
            .icon = fields[1],
            .glyph = {},
            .changes = {},
        });
    }
    if (!runtimes.changes.isEmpty()) {
        runtimes.detail = i18ncp("@info", "%1 component", "%1 components", runtimes.changes.size());
        m_items.append(runtimes);
    }
}

QString FlatpakSource::itemIn(const QString &line) const
{
    const auto it = std::ranges::find_if(m_references, [&line](const auto &reference) {
        return line.contains(reference.first);
    });
    return it == m_references.end() ? QString() : it->second;
}

void FlatpakSource::install()
{
    const auto started = std::make_shared<int>(0);
    const auto follow = [this, started](const QString &line) {
        const QString item = itemIn(line);
        if (!item.isEmpty()) {
            const double done = double((*started)++) / std::max<double>(m_references.size(), 1);
            Q_EMIT progress(std::min(done, 1.0), i18nc("@info:status", "Installing"), item);
        }
    };
    run(
        s_flatpak,
        {u"update"_s, u"--noninteractive"_s, u"--assumeyes"_s},
        [this](int exitCode, const QByteArray &, const QString &error) {
            if (exitCode == 0) {
                m_items.clear();
                m_references.clear();
                Q_EMIT finished({});
                return;
            }
            // Some may have been installed: see which ones are left.
            list(error);
        },
        follow);
}

QList<UpdateSource::Item> FirmwareSource::parse(const QByteArray &json)
{
    QList<Item> items;
    for (const QJsonValue &value : QJsonDocument::fromJson(json).object()["Devices"_L1].toArray()) {
        const QJsonObject device = value.toObject();
        const QJsonArray releases = device["Releases"_L1].toArray();
        if (releases.isEmpty()) {
            continue;
        }
        const QJsonObject release = releases.first().toObject();
        QStringList changes = plainLines(release["Description"_L1].toString());
        // What has to be done by hand afterwards, such as unplugging it.
        if (const QString message = release["UpdateMessage"_L1].toString(device["UpdateMessage"_L1].toString()); !message.isEmpty()) {
            changes << message;
        }
        items.append(Item{
            .id = device["DeviceId"_L1].toString(),
            .name = device["Name"_L1].toString(),
            .detail = i18nc("@info installed version and new one", "%1 → %2", device["Version"_L1].toString(), release["Version"_L1].toString()),
            .icon = {},
            .glyph = u"developer_board"_s,
            .changes = changes,
        });
    }
    return items;
}

bool FirmwareSource::isAvailable() const
{
    return isInstalled(s_fwupd);
}

bool FirmwareSource::isOptional() const
{
    return true;
}

bool FirmwareSource::isRestartPending() const
{
    return m_restartPending;
}

void FirmwareSource::check()
{
    // The list of what there is, which not every system downloads by itself. It does nothing if it already has that of
    // today, and without network the one from before is enough.
    run(s_fwupd, {u"refresh"_s, u"--json"_s}, [this](int, const QByteArray &, const QString &) {
        list({});
    });
}

void FirmwareSource::list(const QString &earlierError)
{
    const QStringList arguments{u"get-updates"_s, u"--json"_s, u"--no-unreported-check"_s, u"--no-metadata-check"_s};
    run(s_fwupd, arguments, [this, earlierError](int exitCode, const QByteArray &output, const QString &) {
        m_items = exitCode == 0 || exitCode == s_fwupdNothing ? parse(output) : QList<Item>();
        // It is only a yes if it says so: the ones before 2.0.5 do not know the question.
        run(s_fwupd, {u"check-reboot-needed"_s, u"--json"_s}, [this, earlierError](int exitCode, const QByteArray &, const QString &) {
            m_restartPending = exitCode == 0;
            // Many computers have nothing that it can handle, and that is not worth a warning.
            Q_EMIT finished(earlierError);
        });
    });
}

void FirmwareSource::install()
{
    Q_EMIT finished({});
}

void FirmwareSource::installOne(const QString &id)
{
    // How far it is goes back and forth, and with --json it is not said. The questions are asked here, before this.
    Q_EMIT progress(-1, i18nc("@info:status", "Installing"), id);
    const QStringList arguments{u"update"_s,
                                id,
                                u"--json"_s,
                                u"--assume-yes"_s,
                                u"--no-unreported-check"_s,
                                u"--no-metadata-check"_s,
                                u"--no-remote-check"_s,
                                u"--no-reboot-check"_s};
    run(s_fwupd, arguments, [this](int exitCode, const QByteArray &output, const QString &error) {
        if (exitCode == 0) {
            list({});
            return;
        }
        const QString reason = firmwareError(output);
        list(!reason.isEmpty() ? reason : !error.isEmpty() ? error : i18nc("@info", "The firmware could not be installed."));
    });
}
