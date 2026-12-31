#include "shutdown.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDebug>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>

#include <climits>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace
{
constexpr quint64 s_skipInhibitors = 1 << 4; // SD_LOGIND_SKIP_INHIBITORS

QDBusMessage toManager(const QString &method)
{
    return QDBusMessage::createMethodCall(u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, method);
}

QDBusMessage toSessionServer(const QString &method)
{
    return QDBusMessage::createMethodCall(u"org.kde.ksmserver"_s, u"/KSMServer"_s, u"org.kde.KSMServerInterface"_s, method);
}

QDBusMessage toKWin(const QString &method)
{
    return QDBusMessage::createMethodCall(u"org.kde.KWin"_s, u"/Session"_s, u"org.kde.KWin.Session"_s, method);
}

QString loginMode()
{
    const auto config = KSharedConfig::openConfig(u"ksmserverrc"_s);
    config->reparseConfiguration();
    return KConfigGroup(config, u"General"_s).readEntry("loginMode", "restorePreviousLogout");
}
}

/** What polkit wants to know of who asks: here, the name on the bus. */
struct Subject {
    QString kind;
    QVariantMap details;
};
Q_DECLARE_METATYPE(Subject)
QDBusArgument &operator<<(QDBusArgument &argument, const Subject &subject)
{
    argument.beginStructure();
    argument << subject.kind << subject.details;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, Subject &subject)
{
    argument.beginStructure();
    argument >> subject.kind >> subject.details;
    argument.endStructure();
    return argument;
}

Shutdown::Shutdown(Windows *windows, const QDBusConnection &session, const QDBusConnection &system, const Settings &settings, QObject *parent)
    : QObject(parent)
    , m_windows(windows)
    , m_session(session)
    , m_system(system)
    , m_settings(settings)
    , m_apps(windows, session)
    , m_inhibitors(system)
{
    qDBusRegisterMetaType<Subject>();
    qDBusRegisterMetaType<QMap<QString, QString>>();
    m_reveal.setSingleShot(true);
    connect(&m_reveal, &QTimer::timeout, this, [this] {
        setView(Everything);
    });
    // An application can close a window just before opening another.
    m_check.setSingleShot(true);
    m_check.setInterval(200ms);
    connect(&m_check, &QTimer::timeout, this, &Shutdown::check);
    const auto look = qOverload<>(&QTimer::start);
    connect(&m_apps, &Apps::countChanged, &m_check, look);
    connect(&m_inhibitors, &Inhibitors::read, &m_check, look);
    connect(&m_apps, &Apps::needsUser, this, &Shutdown::visit);
}

Shutdown::Action Shutdown::action() const
{
    return m_action;
}

Shutdown::View Shutdown::view() const
{
    return m_view;
}

bool Shutdown::isLeaving() const
{
    return m_leaving;
}

QString Shutdown::visited() const
{
    return m_visitedName;
}

Apps *Shutdown::apps()
{
    return &m_apps;
}

Inhibitors *Shutdown::inhibitors()
{
    return &m_inhibitors;
}

void Shutdown::setView(View view)
{
    if (view != m_view) {
        m_view = view;
        Q_EMIT changed();
    }
}

void Shutdown::logout()
{
    start(SignOut);
}

void Shutdown::logoutAndShutdown()
{
    start(ShutDown);
}

void Shutdown::logoutAndReboot()
{
    start(Restart);
}

void Shutdown::saveSession()
{
    if (m_action != Nothing) {
        return;
    }
    if (loginMode() == "restoreSavedSession"_L1) {
        m_session.call(toSessionServer(u"saveCurrentSession"_s), QDBus::NoBlock);
        QProcess::execute(m_settings.saver, {});
    }
    Q_EMIT finished();
}

void Shutdown::start(Action action)
{
    if (m_action != Nothing) {
        // Whoever asks again while using an application wants it to go on.
        if (m_view == Visiting) {
            resume();
        }
        return;
    }
    m_action = action;
    Q_EMIT changed();
    // It can take as long as the user takes to answer to an application.
    auto watcher = new QDBusPendingCallWatcher(m_session.asyncCall(toSessionServer(u"closeSession"_s), INT_MAX), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusReply<bool> closed = watcher->reply();
        if (!closed.isValid()) {
            qWarning() << "ksmserver has not closed its applications:" << closed.error().message();
        } else if (!closed.value()) {
            end();
            return;
        }
        rememberWindows();
    });
}

void Shutdown::rememberWindows()
{
    if (loginMode() != "restorePreviousLogout"_L1) {
        closeWindows();
        return;
    }
    // Before any of them is closed.
    auto process = new QProcess(this);
    process->setProcessChannelMode(QProcess::ForwardedChannels);
    const auto next = [this, process] {
        process->disconnect(this);
        process->deleteLater();
        closeWindows();
    };
    connect(process, &QProcess::finished, this, next);
    connect(process, &QProcess::errorOccurred, this, next);
    QTimer::singleShot(10s, process, &QProcess::kill);
    process->start(m_settings.saver, {});
}

void Shutdown::closeWindows()
{
    if (!m_windows->isAvailable()) {
        letKWinClose();
        return;
    }
    m_closing = true;
    if (m_action != SignOut) {
        m_inhibitors.begin();
    }
    m_apps.begin();
    m_reveal.start(m_settings.quiet);
    m_check.start();
}

void Shutdown::giveUpShowing()
{
    if (m_closing && !m_leaving) {
        m_closing = false;
        m_apps.stop();
        m_inhibitors.stop();
        letKWinClose();
    }
}

void Shutdown::letKWinClose()
{
    auto watcher = new QDBusPendingCallWatcher(m_session.asyncCall(toKWin(u"closeWaylandWindows"_s), INT_MAX), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusReply<bool> closed = watcher->reply();
        if (closed.isValid() && closed.value()) {
            leave();
        } else {
            cancel();
        }
    });
}

bool Shutdown::systemAllows() const
{
    return m_action == SignOut || m_authorized || (m_inhibitors.isKnown() && m_inhibitors.count() == 0);
}

void Shutdown::check()
{
    if (!m_closing || m_leaving) {
        return;
    }
    if (m_apps.count() == 0 && systemAllows()) {
        leave();
    } else if (m_view == Visiting && !m_apps.contains(m_visited)) {
        resume();
    }
}

void Shutdown::visit(qint64 pid)
{
    if (!m_closing || m_leaving || !m_apps.contains(pid)) {
        return;
    }
    m_reveal.stop();
    m_visited = pid;
    m_visitedName = m_apps.nameOf(pid);
    m_view = Visiting;
    Q_EMIT changed();
    // First out of the way, and then the other one to the front.
    m_apps.activate(pid);
}

void Shutdown::resume()
{
    if (m_view == Visiting) {
        m_visited = 0;
        m_visitedName.clear();
        m_apps.again();
        setView(Everything);
    }
}

void Shutdown::force()
{
    if (!m_closing || m_leaving || m_forced) {
        return;
    }
    if (systemAllows()) {
        m_forced = true;
        m_apps.endAll();
        // One that not even so ends goes with its session.
        QTimer::singleShot(m_apps.mercy + 2s, this, [this] {
            if (m_forced) {
                leave();
            }
        });
        return;
    }
    // Now, while there is still a desktop that can ask for the password.
    const View before = m_view;
    m_reveal.stop();
    setView(Hidden);
    auto call = QDBusMessage::createMethodCall(u"org.freedesktop.PolicyKit1"_s,
                                               u"/org/freedesktop/PolicyKit1/Authority"_s,
                                               u"org.freedesktop.PolicyKit1.Authority"_s,
                                               u"CheckAuthorization"_s);
    const Subject subject{u"system-bus-name"_s, {{u"name"_s, m_system.baseService()}}};
    call << QVariant::fromValue(subject)
         << (m_action == Restart ? u"org.freedesktop.login1.reboot-ignore-inhibit"_s : u"org.freedesktop.login1.power-off-ignore-inhibit"_s)
         << QVariant::fromValue(QMap<QString, QString>()) << uint(1) << QString();
    auto watcher = new QDBusPendingCallWatcher(m_system.asyncCall(call, INT_MAX), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, before] {
        watcher->deleteLater();
        if (!m_closing || m_leaving) {
            return;
        }
        const QVariant answer = watcher->reply().arguments().value(0);
        bool authorized = false;
        if (watcher->reply().type() == QDBusMessage::ReplyMessage && answer.canConvert<QDBusArgument>()) {
            const auto argument = answer.value<QDBusArgument>();
            argument.beginStructure();
            argument >> authorized;
        }
        setView(before == Hidden ? Everything : before);
        if (authorized) {
            m_authorized = true;
            force();
        }
    });
}

void Shutdown::cancel()
{
    if (m_leaving) {
        return;
    }
    m_session.call(toSessionServer(u"resetLogout"_s), QDBus::NoBlock);
    end();
}

void Shutdown::end()
{
    m_reveal.stop();
    m_check.stop();
    m_apps.stop();
    m_inhibitors.stop();
    m_action = Nothing;
    m_view = Hidden;
    m_closing = m_leaving = m_forced = m_authorized = false;
    Q_EMIT changed();
    Q_EMIT finished();
}

void Shutdown::leave()
{
    if (m_leaving) {
        return;
    }
    m_leaving = true;
    m_reveal.stop();
    m_check.stop();
    m_inhibitors.stop();
    // What was on screen stays until the session takes it away.
    if (m_view == Visiting) {
        m_view = Everything;
    }
    Q_EMIT changed();

    const QStringList folders =
        QStandardPaths::locateAll(QStandardPaths::GenericConfigLocation, u"plasma-workspace/shutdown"_s, QStandardPaths::LocateDirectory);
    for (const QString &folder : folders) {
        const QFileInfoList scripts = QDir(folder).entryInfoList(QDir::Files);
        for (const QFileInfo &script : scripts) {
            const QString name = script.fileName();
            if (!name.endsWith('~'_L1) && !name.endsWith(".bak"_L1) && !(name.startsWith('%'_L1) && name.endsWith('%'_L1))
                && !(name.startsWith('#'_L1) && name.endsWith('#'_L1))) {
                QProcess::execute(script.absoluteFilePath(), {});
            }
        }
    }

    const auto toSystemd = [](const QString &path, const QString &interface, const QString &method, const QVariantList &arguments) {
        auto call = QDBusMessage::createMethodCall(u"org.freedesktop.systemd1"_s, path, interface, method);
        call.setArguments(arguments);
        return call;
    };
    const QString manager = u"org.freedesktop.systemd1.Manager"_s;
    const QString root = u"/org/freedesktop/systemd1"_s;
    bool managed = false;
    const QDBusReply<QDBusObjectPath> unit = m_session.call(toSystemd(root, manager, u"GetUnit"_s, {u"plasma-workspace.target"_s}));
    if (unit.isValid()) {
        const QDBusReply<QVariant> state = m_session.call(
            toSystemd(unit.value().path(), u"org.freedesktop.DBus.Properties"_s, u"Get"_s, {u"org.freedesktop.systemd1.Unit"_s, u"ActiveState"_s}));
        managed = state.isValid() && state.value().toString() == "active"_L1;
    }
    if (managed) {
        m_session.call(toSystemd(root, manager, u"StopUnit"_s, {u"graphical-session.target"_s, u"fail"_s}));
    } else {
        m_session.call(QDBusMessage::createMethodCall(u"org.kde.ksmserver"_s, u"/MainApplication"_s, u"org.qtproject.Qt.QCoreApplication"_s, u"quit"_s));
        m_session.call(toKWin(u"quit"_s));
    }
    turnOff();
}

void Shutdown::turnOff()
{
    if (m_action == Restart || m_action == ShutDown) {
        const QString method = m_action == Restart ? u"Reboot"_s : u"PowerOff"_s;
        QDBusMessage call = toManager(m_authorized ? method + "WithFlags"_L1 : method);
        call << (m_authorized ? QVariant(s_skipInhibitors) : QVariant(true));
        call.setInteractiveAuthorizationAllowed(true);
        const QDBusMessage answer = m_system.call(call);
        if (answer.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "The computer cannot be turned off:" << answer.errorMessage();
        }
    }
    Q_EMIT finished();
}
