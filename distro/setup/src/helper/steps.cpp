#include "steps.h"

#include "username.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>

#include <cstdio>
#include <pwd.h>

using namespace Qt::StringLiterals;

namespace Steps
{
namespace
{
constexpr int s_soon = 60;
/** Tetragon and the lists of the DNS are downloaded, and the internet may be slow. */
constexpr int s_download = 15 * 60;

const QString s_done = u"/etc/plasma-setup-done"_s;
const QString s_authorization = u"/etc/polkit-1/rules.d/00-merlos-setup-protection.rules"_s;
const QString s_avatars = u"/usr/share/plasma/avatars/"_s;

bool matches(const QString &text, const QString &pattern)
{
    return QRegularExpression(QRegularExpression::anchoredPattern(pattern)).match(text).hasMatch();
}

bool write(const QString &path, const QByteArray &text)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate) && file.write(text) == text.size() && file.flush()
        && file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
}

/** A new account, with what is needed to do things in its name. */
class Account
{
public:
    Account(const Host &host, const QString &name, const Person &person)
        : m_host(host)
        , m_name(name)
        , m_person(person)
    {
    }

    /** Never as administrator: its folder is its own, with whatever links it may have. */
    Ran run(const QStringList &command, const QByteArray &input = {}, int seconds = s_soon) const
    {
        return m_host.run(wrapped(command), input, seconds);
    }
    Ran runStreaming(const QStringList &command,
                     const QByteArray &input,
                     int seconds,
                     const std::function<void(const QByteArray &)> &onLine) const
    {
        const QStringList full = wrapped(command);
        if (m_host.runStreaming) {
            return m_host.runStreaming(full, input, seconds, onLine);
        }
        const Ran ran = m_host.run(full, input, seconds);
        for (const QByteArray &line : ran.out.split('\n')) {
            if (!line.trimmed().isEmpty()) {
                onLine(line);
            }
        }
        return ran;
    }
    QStringList wrapped(const QStringList &command) const
    {
        const QStringList clean{
            u"runuser"_s,
            u"-u"_s,
            m_name,
            u"--"_s,
            u"env"_s,
            u"-i"_s,
            u"PATH=/usr/local/bin:/usr/bin:/usr/sbin"_s,
            u"LANG=C.UTF-8"_s,
            u"HOME="_s + m_person.home,
            u"USER="_s + m_name,
            u"LOGNAME="_s + m_name,
            u"SHELL=/bin/bash"_s,
        };
        return clean + command;
    }
    bool config(const QString &file, const QStringList &groups, const QString &key, const QString &value) const
    {
        QStringList command{u"kwriteconfig6"_s, u"--file"_s, file};
        for (const QString &group : groups) {
            command << u"--group"_s << group;
        }
        return run(command + QStringList{u"--key"_s, key, value}).ok();
    }
    bool save(const QString &path, const QByteArray &text) const
    {
        return run({u"sh"_s, u"-c"_s, u"umask 077 && mkdir -p \"$(dirname \"$1\")\" && cat > \"$1\""_s, u"sh"_s, m_person.home + u'/' + path}, text).ok();
    }
    const QString &name() const
    {
        return m_name;
    }
    const Person &person() const
    {
        return m_person;
    }

private:
    const Host &m_host;
    QString m_name;
    Person m_person;
};

/** The language, the keyboard, the time and the name of the computer. */
bool setSystem(const QJsonObject &request, const Host &host)
{
    bool all = true;
    const auto run = [&](const QStringList &command) {
        const Ran ran = host.run(command, {}, s_soon);
        if (!ran.ok()) {
            all = false;
            fprintf(stderr, "%s: %s\n", qPrintable(command.first()), qPrintable(ran.error));
        }
    };
    QStringList locale{u"localectl"_s, u"set-locale"_s};
    const QJsonArray lines = request[u"locale"_s].toArray();
    for (const QJsonValue &line : lines) {
        locale << line.toString();
    }
    run(locale);
    const QJsonObject keyboard = request[u"keyboard"_s].toObject();
    run({u"localectl"_s, u"set-x11-keymap"_s, keyboard[u"layout"_s].toString(), u"pc105"_s, keyboard[u"variant"_s].toString()});
    run({u"timedatectl"_s, u"set-timezone"_s, request[u"timeZone"_s].toString()});
    if (const QString name = request[u"hostName"_s].toString(); !name.isEmpty()) {
        run({u"hostnamectl"_s, u"set-hostname"_s, name});
    }
    return all;
}

/** The groups that plasma-setup would put it in: that of the administrators. */
QStringList groupsOf(const Host &host)
{
    QStringList groups = QSettings(host.root + u"/etc/xdg/plasmasetuprc"_s, QSettings::IniFormat).value(u"Accounts/UserGroups"_s).toStringList();
    for (QString &group : groups) {
        group = group.trimmed();
    }
    groups.removeAll(QString());
    return groups.isEmpty() ? QStringList{u"wheel"_s} : groups;
}

/** What went wrong, or nothing. Halfway it leaves no account: one without a password could never be used. */
QString createAccount(const QJsonObject &account, const Host &host)
{
    const QString name = account[u"name"_s].toString();
    const Ran added =
        host.run({u"useradd"_s, u"-m"_s, u"-U"_s, u"-G"_s, groupsOf(host).join(u','), u"-c"_s, account[u"fullName"_s].toString(), name}, {}, s_soon);
    QString error;
    if (!added.ok()) {
        error = u"useradd: "_s + added.error;
    } else {
        QByteArray line = name.toUtf8() + ':' + account[u"password"_s].toString().toUtf8() + '\n';
        const Ran set = host.run({u"chpasswd"_s}, line, s_soon);
        line.fill('\0');
        if (!set.ok()) {
            error = u"chpasswd: "_s + set.error;
        } else if (!host.person(name)) {
            error = u"useradd: "_s + name;
        }
    }
    // 9 is that it was already there, so it is not ours.
    if (!error.isEmpty() && added.code != 9) {
        host.run({u"userdel"_s, u"-r"_s, name}, {}, s_soon);
    }
    return error;
}

bool setAvatar(const Account &account, const QString &picture, const Host &host)
{
    if (picture.isEmpty()) {
        return true;
    }
    const auto call = [&host](const QStringList &arguments) {
        return host.run(QStringList{u"busctl"_s, u"call"_s, u"--quiet"_s, u"org.freedesktop.Accounts"_s} + arguments, {}, s_soon).ok();
    };
    // Asking for it first, because the service may not have noticed yet that it exists.
    return call({u"/org/freedesktop/Accounts"_s, u"org.freedesktop.Accounts"_s, u"CacheUser"_s, u"s"_s, account.name()})
        && call({u"/org/freedesktop/Accounts/User"_s + QString::number(account.person().uid),
                 u"org.freedesktop.Accounts.User"_s,
                 u"SetIconFile"_s,
                 u"s"_s,
                 picture});
}

bool setLook(const Account &account, const QJsonObject &request, const Host &host)
{
    const QJsonObject look = request[u"look"_s].toObject(), keyboard = request[u"keyboard"_s].toObject();
    const bool dark = look[u"dark"_s].toBool();
    const QString accent = look[u"accent"_s].toString().mid(1), wallpaper = look[u"wallpaper"_s].toString();

    // KWin does not read the keyboard of the system.
    bool all = account.config(u"kxkbrc"_s, {u"Layout"_s}, u"Use"_s, u"true"_s)
        && account.config(u"kxkbrc"_s, {u"Layout"_s}, u"LayoutList"_s, keyboard[u"layout"_s].toString())
        && account.config(u"kxkbrc"_s, {u"Layout"_s}, u"VariantList"_s, keyboard[u"variant"_s].toString());

    // Only the name of the theme: its colours, its icons and its panels are taken from it in the first session.
    // Which one it is depends on what each package adds to the environment of the session: Merlon goes before Merlon Breeze.
    const Ran theme = account.run({u"sh"_s,
                                   u"-c"_s,
                                   u"for file in /etc/xdg/plasma-workspace/env/*.sh; do [ -r \"$file\" ] && . \"$file\"; done >/dev/null 2>&1\n"
                                   "kreadconfig6 --file kdeglobals --group KDE --key \"$1\""_s,
                                   u"sh"_s,
                                   dark ? u"DefaultDarkLookAndFeel"_s : u"DefaultLightLookAndFeel"_s});
    const QString name = QString::fromUtf8(theme.out).trimmed();
    all = theme.ok() && !name.isEmpty() && account.config(u"kdeglobals"_s, {u"KDE"_s}, u"LookAndFeelPackage"_s, name) && all;

    // The size of the screen, as it has been left in the assistant.
    const Ran screens =
        host.run({u"runuser"_s, u"-u"_s, u"plasma-setup"_s, u"--"_s, u"cat"_s, u"/run/plasma-setup/.config/kwinoutputconfig.json"_s}, {}, s_soon);
    if (screens.ok() && !QJsonDocument::fromJson(screens.out).isNull()) {
        all = account.save(u".config/kwinoutputconfig.json"_s, screens.out) && all;
    }

    if (!wallpaper.isEmpty()) {
        all = account.config(u"kscreenlockerrc"_s,
                             {u"Greeter"_s, u"Wallpaper"_s, u"org.kde.image"_s, u"General"_s},
                             u"Image"_s,
                             u"/usr/share/wallpapers/"_s + wallpaper)
            && all;
    }
    if (!wallpaper.isEmpty() || !accent.isEmpty()) {
        // Only Plasma knows how to change these, and it has to be running.
        const QString entry =
            u"[Desktop Entry]\nType=Application\nName=MerlOS\nNoDisplay=true\nOnlyShowIn=KDE;\n"
            "Exec=/usr/libexec/merlos-first-session --wallpaper=%1 --accent=%2\n"_s.arg(wallpaper, accent);
        all = account.save(u".config/autostart/org.merlos.first-session.desktop"_s, entry.toUtf8()) && all;
    }
    return all;
}

/** With aegisctl and in the name of the new account, so that it remembers what was chosen. */
bool protect(const Account &account, const QJsonObject &chosen, const Host &host)
{
    QStringList command{u"aegisctl"_s, u"setup"_s, u"--finish"_s, u"--pkexec"_s, u"--stream"_s};
    if (const QString dns = chosen[u"dns"_s].toString(); !dns.isEmpty()) {
        command << u"--dns"_s << dns;
    }
    if (chosen[u"vpn"_s] == u"warp"_s && chosen[u"terms"_s].toBool()) {
        command << u"--warp"_s << u"--accept-warp-terms"_s;
    }
    // It is not there in every installation, and then there is nothing to turn off.
    if (chosen[u"firewall"_s].isBool()) {
        command << u"--firewall"_s << (chosen[u"firewall"_s].toBool() ? u"on"_s : u"off"_s);
    }
    if (chosen[u"audit"_s].toBool()) {
        command << u"--audit"_s;
    }
    if (chosen[u"sensor"_s].toBool()) {
        command << u"--tetragon"_s;
    }

    // Its password is asked for this, and nobody can write it here. It is for this action only, and until it ends.
    const QString rule =
        uR"(// Of the first boot assistant of MerlOS, while it turns on the protections. It deletes it when it ends.
polkit.addRule(function (action, subject) {
    if (action.id === "io.github.catunlock.aegis.setup" && subject.user === "%1") {
        return polkit.Result.YES;
    }
});
)"_s.arg(account.name());
    const QString file = host.root + s_authorization;
    if (!write(file, rule.toUtf8())) {
        return false;
    }
    // polkit takes a moment to read it.
    account.run({u"sh"_s,
                 u"-c"_s,
                 u"for i in 1 2 3 4 5 6 7 8 9 10; do pkcheck --action-id io.github.catunlock.aegis.setup --process $$ && exit 0; sleep 0.5; done; exit 1"_s});
    const auto report = [&](const QJsonObject &result) {
        const QString part = result[u"part"_s].toString();
        if (!part.isEmpty() && result[u"error"_s].isNull() && (part != u"firewall" || chosen[u"firewall"_s].toBool())) {
            host.say({{u"on"_s, part}});
        }
    };
    bool streamed = false;
    const Ran ran = account.runStreaming(command, {}, s_download, [&](const QByteArray &line) {
        const QJsonDocument doc = QJsonDocument::fromJson(line.trimmed());
        if (doc.isObject()) {
            streamed = true;
            report(doc.object());
        }
    });
    QFile::remove(file);
    // Fallback if aegisctl returned a JSON array instead of NDJSON lines.
    if (!streamed) {
        const QJsonArray results = QJsonDocument::fromJson(ran.out).array();
        for (const QJsonValue &result : results) {
            report(result.toObject());
        }
    }
    if (!ran.ok()) {
        fprintf(stderr, "aegisctl: %s %s\n", ran.out.constData(), qPrintable(ran.error));
    }
    return ran.ok();
}
}

QString problem(const QJsonObject &request, const Host &host)
{
    if (QFile::exists(host.root + s_done) || host.hasPeople()) {
        return u"This computer is already set up."_s;
    }
    const QJsonObject account = request[u"account"_s].toObject();
    const QString password = account[u"password"_s].toString();
    static const QRegularExpression control(u"[\\x00-\\x1f\\x7f]"_s);
    if (UserName::check(account[u"name"_s].toString()) != UserName::Problem::None) {
        return u"That user name cannot be used."_s;
    }
    if (const QString name = account[u"fullName"_s].toString(); name.contains(u':') || name.contains(control)) {
        return u"The name cannot have colons."_s;
    }
    if (password.isEmpty() || password.contains(control)) {
        return u"That password cannot be used."_s;
    }

    const auto inside = [&host](const QString &path, const QString &folder) {
        return QFileInfo(host.root + path).canonicalFilePath().startsWith(QFileInfo(host.root + folder).canonicalFilePath() + u'/');
    };
    const QJsonArray locale = request[u"locale"_s].toArray();
    const bool speaks = !locale.isEmpty() && std::ranges::all_of(locale, [](const QJsonValue &line) {
        return matches(line.toString(), u"(LANG|LANGUAGE|LC_[A-Z]+)=[A-Za-z0-9_.@:-]+"_s);
    });
    const QJsonObject keyboard = request[u"keyboard"_s].toObject(), look = request[u"look"_s].toObject();
    const QString zone = request[u"timeZone"_s].toString(), host_ = request[u"hostName"_s].toString();
    const QString avatar = account[u"avatar"_s].toString(), wallpaper = look[u"wallpaper"_s].toString();
    const QJsonObject protection = request[u"protection"_s].toObject();
    const QList<std::pair<const char *, bool>> checks{
        {"locale", speaks},
        {"keyboard", matches(keyboard[u"layout"_s].toString(), u"[a-z]+"_s) && matches(keyboard[u"variant"_s].toString(), u"[A-Za-z0-9_-]*"_s)},
        {"timeZone", matches(zone, u"[A-Za-z0-9_+/-]+"_s) && inside(u"/usr/share/zoneinfo/"_s + zone, u"/usr/share/zoneinfo"_s)},
        {"hostName", host_.isEmpty() || UserName::isHostName(host_)},
        {"avatar", avatar.isEmpty() || (avatar.startsWith(s_avatars) && inside(avatar, s_avatars))},
        {"accent", matches(look[u"accent"_s].toString(), u"(#[0-9a-f]{6})?"_s)},
        {"wallpaper",
         wallpaper.isEmpty() || (matches(wallpaper, u"[A-Za-z0-9_-]+"_s) && inside(u"/usr/share/wallpapers/"_s + wallpaper, u"/usr/share/wallpapers"_s))},
        {"protection", QStringList{QString(), u"filtered"_s, u"encrypted"_s}.contains(protection[u"dns"_s].toString())},
    };
    for (const auto &[what, right] : checks) {
        if (!right) {
            return u"“%1” is not valid."_s.arg(QLatin1StringView(what));
        }
    }
    return {};
}

int run(const QJsonObject &request, const Host &host)
{
    const auto step = [&host](const QString &name) {
        host.say({{u"step"_s, name}});
    };
    const auto check = [&host](const QString &name, bool done) {
        if (!done) {
            host.say({{u"skipped"_s, name}});
        }
    };
    const auto fail = [&host](const QString &error) {
        host.say({{u"error"_s, error.trimmed()}});
        return 1;
    };

    if (const QString wrong = problem(request, host); !wrong.isEmpty()) {
        return fail(wrong);
    }
    // The account goes first: what is wrong with it can be changed and tried again.
    const QJsonObject asked = request[u"account"_s].toObject();
    const QString name = asked[u"name"_s].toString();
    step(u"account"_s);
    if (const QString error = createAccount(asked, host); !error.isEmpty()) {
        return fail(error);
    }
    const Account account(host, name, *host.person(name));

    // From here on there is somebody to sign in: neither this assistant nor that of KDE is needed any more, even if the
    // computer is turned off now.
    write(host.root + s_done, "Set up by the assistant of MerlOS\n");
    for (const QString &manager : {u"plasmalogin"_s, u"sddm"_s}) {
        QFile::remove(host.root + u"/etc/%1.conf.d/99-plasma-setup.conf"_s.arg(manager));
    }

    step(u"system"_s);
    check(u"system"_s, setSystem(request, host));
    step(u"look"_s);
    check(u"avatar"_s, setAvatar(account, asked[u"avatar"_s].toString(), host));
    check(u"look"_s, setLook(account, request, host));
    if (const QJsonObject protection = request[u"protection"_s].toObject(); !protection.isEmpty()) {
        step(u"protection"_s);
        check(u"protection"_s, protect(account, protection, host));
    }
    // What SELinux calls each of its files, as they have not been made by its own session.
    host.run({u"restorecon"_s, u"-R"_s, account.person().home}, {}, s_soon);
    return 0;
}

Host thisComputer()
{
    Host host;
    const auto exec = [](const QStringList &command, const QByteArray &input, int seconds, const std::function<void(const QByteArray &)> &onLine) {
        QProcess process;
        process.setWorkingDirectory(u"/"_s);
        process.start(command.first(), command.mid(1));
        Ran ran;
        if (!process.waitForStarted()) {
            ran.error = process.errorString();
            return ran;
        }
        process.write(input);
        process.closeWriteChannel();
        QByteArray pending;
        QByteArray errBuf;
        const auto flushLines = [&](bool all) {
            while (true) {
                const qsizetype nl = pending.indexOf('\n');
                if (nl < 0) {
                    break;
                }
                const QByteArray line = pending.left(nl);
                pending.remove(0, nl + 1);
                if (onLine && !line.trimmed().isEmpty()) {
                    onLine(line);
                }
            }
            if (all && onLine && !pending.trimmed().isEmpty()) {
                onLine(pending);
                pending.clear();
            }
        };
        QElapsedTimer elapsed;
        elapsed.start();
        const qint64 limitMs = qint64(seconds) * 1000;
        while (process.state() != QProcess::NotRunning) {
            const qint64 left = limitMs - elapsed.elapsed();
            if (left <= 0) {
                process.kill();
                process.waitForFinished();
                ran.error = process.errorString();
                return ran;
            }
            if (process.waitForReadyRead(int(std::min<qint64>(left, 500)))) {
                const QByteArray chunk = process.readAllStandardOutput();
                ran.out.append(chunk);
                pending.append(chunk);
                flushLines(false);
            }
            errBuf.append(process.readAllStandardError());
        }
        const QByteArray tail = process.readAllStandardOutput();
        ran.out.append(tail);
        pending.append(tail);
        flushLines(true);
        errBuf.append(process.readAllStandardError());
        ran.code = process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
        ran.error = QString::fromLocal8Bit(errBuf).trimmed();
        return ran;
    };
    host.run = [exec](const QStringList &command, const QByteArray &input, int seconds) {
        return exec(command, input, seconds, {});
    };
    host.runStreaming = exec;
    host.person = [](const QString &user) -> std::optional<Person> {
        const passwd *found = getpwnam(user.toUtf8().constData());
        return found ? std::optional(Person{found->pw_uid, QString::fromLocal8Bit(found->pw_dir)}) : std::nullopt;
    };
    host.hasPeople = [] {
        bool found = false;
        setpwent();
        while (const passwd *one = getpwent()) {
            found = found || (one->pw_uid >= 1000 && one->pw_uid <= 60000);
        }
        endpwent();
        return found;
    };
    host.say = [](const QJsonObject &what) {
        const QByteArray line = QJsonDocument(what).toJson(QJsonDocument::Compact) + '\n';
        fwrite(line.constData(), 1, line.size(), stdout);
        fflush(stdout);
    };
    return host;
}
}
