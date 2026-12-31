#include "updates.h"

#include <KConfigGroup>
#include <KFormat>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QProcess>

using namespace Qt::StringLiterals;

namespace
{
std::vector<std::unique_ptr<UpdateSource>> allSources(bool withApps)
{
    std::vector<std::unique_ptr<UpdateSource>> sources;
    sources.push_back(std::make_unique<OstreeSource>());
    if (withApps) {
        sources.push_back(std::make_unique<FlatpakSource>());
    }
    sources.push_back(std::make_unique<FirmwareSource>());
    return sources;
}

// It is not a setting: it goes where applications keep their state.
KConfigGroup state()
{
    return KSharedConfig::openStateConfig()->group(u"Updates"_s);
}
constexpr auto s_lastCheck = "LastCheck";
}

Updates::Updates(bool withApps, QObject *parent)
    : Updates(allSources(withApps), parent)
{
}

Updates::Updates(std::vector<std::unique_ptr<UpdateSource>> sources, QObject *parent)
    : QObject(parent)
    , m_sources(std::move(sources))
{
    std::erase_if(m_sources, [](const auto &source) {
        return !source->isAvailable();
    });
    for (const auto &source : m_sources) {
        UpdateSource *const one = source.get();
        connect(one, &UpdateSource::finished, this, [this, one](const QString &error) {
            sourceFinished(one, error);
        });
        connect(one, &UpdateSource::progress, this, [this](double done, const QString &step, const QString &item) {
            if (m_state == Installing && done >= 0) {
                // Each source counts the same: how long it will take is not known.
                done = (double(m_queued - m_queue.size()) + done) / double(m_queued);
            }
            setProgress(done, step);
            if (m_current != item) {
                m_current = item;
                Q_EMIT changed();
            }
        });
    }
}

bool Updates::isBusy() const
{
    return m_loading || m_state == Checking || m_state == Installing;
}

Updates::State Updates::state() const
{
    return m_state;
}

QVariantList Updates::list(bool optional) const
{
    QVariantList result;
    for (const auto &source : m_sources) {
        if (source->isOptional() != optional) {
            continue;
        }
        for (const UpdateSource::Item &item : source->items()) {
            result.append(QVariantMap{
                {u"id"_s, item.id},
                {u"name"_s, item.name},
                {u"detail"_s, item.detail},
                {u"icon"_s, item.icon},
                {u"glyph"_s, item.glyph},
                {u"changes"_s, item.changes},
                {u"current"_s, m_state == Installing && item.id == m_current},
            });
        }
    }
    return result;
}

QVariantList Updates::items() const
{
    return list(false);
}

QVariantList Updates::optionalItems() const
{
    return list(true);
}

QVariantList Updates::versions() const
{
    for (const auto &source : m_sources) {
        if (const auto system = qobject_cast<const OstreeSource *>(source.get())) {
            QVariantList versions = system->versions();
            for (QVariant &version : versions) {
                QVariantMap map = version.toMap();
                map[u"installed"_s] = QLocale().toString(map[u"installed"_s].toDateTime(), QLocale::ShortFormat);
                version = map;
            }
            return versions;
        }
    }
    return {};
}

bool Updates::isRestartPending() const
{
    return std::ranges::any_of(m_sources, [](const auto &source) {
        return source->isRestartPending();
    });
}

bool Updates::includesApps() const
{
    return std::ranges::any_of(m_sources, [](const auto &source) {
        return qobject_cast<const FlatpakSource *>(source.get()) != nullptr;
    });
}

bool Updates::includesSystem() const
{
    return std::ranges::any_of(m_sources, [](const auto &source) {
        return qobject_cast<const OstreeSource *>(source.get()) != nullptr;
    });
}

QString Updates::error() const
{
    return m_errors.join(u'\n');
}

QString Updates::lastCheck() const
{
    const QDateTime when = ::state().readEntry(s_lastCheck, QDateTime());
    return when.isValid() ? KFormat().formatRelativeDateTime(when, QLocale::ShortFormat) : QString();
}

double Updates::progress() const
{
    return m_progress;
}

QString Updates::step() const
{
    return m_step;
}

void Updates::setProgress(double done, const QString &step)
{
    m_progress = done;
    m_step = step;
    Q_EMIT progressChanged();
}

void Updates::ask(void (UpdateSource::*question)())
{
    m_errors.clear();
    m_waiting = int(m_sources.size());
    setProgress(-1, {});
    for (const auto &source : m_sources) {
        ((*source).*question)();
    }
    if (m_sources.empty()) {
        m_waiting = 1;
        sourceFinished(nullptr, {});
    }
}

void Updates::load()
{
    if (!isBusy() && !m_checked) {
        m_loading = true;
        ask(&UpdateSource::load);
    }
}

void Updates::check()
{
    if (m_state == Checking || m_state == Installing) {
        return;
    }
    if (m_loading) {
        // Its answers would be taken for those of the check.
        connect(this, &Updates::changed, this, &Updates::check, Qt::ConnectionType(Qt::QueuedConnection | Qt::SingleShotConnection));
        return;
    }
    m_checked = true;
    m_state = Checking;
    Q_EMIT changed();
    ask(&UpdateSource::check);
}

void Updates::checkOnce()
{
    if (!m_checked) {
        check();
    }
}

void Updates::install()
{
    if (isBusy()) {
        return;
    }
    QList<UpdateSource *> queue;
    for (const auto &source : m_sources) {
        if (!source->isOptional() && !source->items().isEmpty()) {
            queue.append(source.get());
        }
    }
    if (!queue.isEmpty()) {
        startInstalling(queue);
        queue.first()->install();
    }
}

void Updates::installOptional(const QString &id)
{
    if (isBusy()) {
        return;
    }
    const auto source = std::ranges::find_if(m_sources, [&id](const auto &source) {
        return source->isOptional() && std::ranges::find(source->items(), id, &UpdateSource::Item::id) != source->items().end();
    });
    if (source != m_sources.end()) {
        startInstalling({source->get()});
        (*source)->installOne(id);
    }
}

void Updates::startInstalling(const QList<UpdateSource *> &queue)
{
    m_queue = queue;
    m_queued = queue.size();
    m_errors.clear();
    m_state = Installing;
    m_keepRunning.emplace();
    setProgress(0, {});
    Q_EMIT changed();
}

void Updates::sourceFinished(UpdateSource *source, const QString &error)
{
    // What cannot be found out without being asked for is not worth a warning.
    if (!error.isEmpty() && !m_loading) {
        m_errors << error;
    }
    if (m_state == Installing) {
        if (m_queue.isEmpty() || source != m_queue.first()) {
            return;
        }
        m_queue.removeFirst();
        if (!m_queue.isEmpty()) {
            Q_EMIT changed();
            m_queue.first()->install();
            return;
        }
    } else if (--m_waiting > 0) {
        return;
    }

    const bool wasInstalling = m_state == Installing;
    const bool wasChecking = m_state == Checking;
    m_loading = false;
    m_current.clear();
    if (wasChecking && m_errors.isEmpty()) {
        ::state().writeEntry(s_lastCheck, QDateTime::currentDateTime());
    }
    // What the network does not know yet is not "up to date".
    m_state = !items().isEmpty() ? Available : !m_errors.isEmpty() ? Failed : wasInstalling || m_checked ? UpToDate : Unknown;
    setProgress(0, {});
    Q_EMIT changed();
    if (wasInstalling) {
        Q_EMIT installed();
        // Last of all: without windows, the application ends here.
        m_keepRunning.reset();
    }
}

void Updates::restart() const
{
    const auto message = QDBusMessage::createMethodCall(u"org.kde.LogoutPrompt"_s, u"/LogoutPrompt"_s, u"org.kde.LogoutPrompt"_s, u"promptReboot"_s);
    QDBusConnection::sessionBus().asyncCall(message);
}

void Updates::openDiscover() const
{
    QProcess::startDetached(u"plasma-discover"_s, {u"--mode"_s, u"update"_s});
}
