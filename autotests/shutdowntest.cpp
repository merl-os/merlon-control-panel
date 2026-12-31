#include "shutdown.h"
#include "screens.h"

#include <KLocalizedString>
#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusContext>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QFile>
#include <QMutex>
#include <QProcess>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

#include <csignal>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

/** What logind says of each thing that does not let the computer shut down. */
struct Inhibition {
    QString what, who, why, mode;
    uint user = 0, process = 0;
};
Q_DECLARE_METATYPE(Inhibition)
QDBusArgument &operator<<(QDBusArgument &argument, const Inhibition &one)
{
    argument.beginStructure();
    argument << one.what << one.who << one.why << one.mode << one.user << one.process;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, Inhibition &one)
{
    argument.beginStructure();
    argument >> one.what >> one.who >> one.why >> one.mode >> one.user >> one.process;
    argument.endStructure();
    return argument;
}
struct Authorization {
    bool authorized = false, challenge = false;
    QMap<QString, QString> details;
};
Q_DECLARE_METATYPE(Authorization)
QDBusArgument &operator<<(QDBusArgument &argument, const Authorization &one)
{
    argument.beginStructure();
    argument << one.authorized << one.challenge << one.details;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, Authorization &one)
{
    argument.beginStructure();
    argument >> one.authorized >> one.challenge >> one.details;
    argument.endStructure();
    return argument;
}
struct PolkitSubject {
    QString kind;
    QVariantMap details;
};
Q_DECLARE_METATYPE(PolkitSubject)
QDBusArgument &operator<<(QDBusArgument &argument, const PolkitSubject &one)
{
    argument.beginStructure();
    argument << one.kind << one.details;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, PolkitSubject &one)
{
    argument.beginStructure();
    argument >> one.kind >> one.details;
    argument.endStructure();
    return argument;
}

/** What is asked of all of the pretended services, in order. They are in a thread of their own: some calls wait for the answer. */
class Calls
{
public:
    void add(const QString &call)
    {
        const QMutexLocker lock(&m_mutex);
        m_calls << call;
    }
    QStringList all()
    {
        const QMutexLocker lock(&m_mutex);
        return m_calls;
    }
    void clear()
    {
        const QMutexLocker lock(&m_mutex);
        m_calls.clear();
    }

private:
    QMutex m_mutex;
    QStringList m_calls;
};
static Calls s_calls;

class FakeSessionServer : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.KSMServerInterface")
public:
    bool agrees = true;
public Q_SLOTS:
    bool closeSession()
    {
        s_calls.add(u"closeSession"_s);
        return agrees;
    }
    void resetLogout()
    {
        s_calls.add(u"resetLogout"_s);
    }
};
class FakeSessionServerApp : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.qtproject.Qt.QCoreApplication")
public Q_SLOTS:
    void quit()
    {
        s_calls.add(u"ksmserver quit"_s);
    }
};
class FakeKWin : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.KWin.Session")
public:
    bool agrees = true;
public Q_SLOTS:
    bool closeWaylandWindows()
    {
        s_calls.add(u"closeWaylandWindows"_s);
        return agrees;
    }
    void quit()
    {
        s_calls.add(u"kwin quit"_s);
    }
};
class FakeLogind : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.login1.Manager")
public:
    QList<Inhibition> inhibitions;
public Q_SLOTS:
    QList<Inhibition> ListInhibitors()
    {
        return inhibitions;
    }
    void PowerOff(bool interactive)
    {
        s_calls.add(u"PowerOff %1"_s.arg(interactive));
    }
    void Reboot(bool interactive)
    {
        s_calls.add(u"Reboot %1"_s.arg(interactive));
    }
    void PowerOffWithFlags(qulonglong flags)
    {
        s_calls.add(u"PowerOffWithFlags %1"_s.arg(flags));
    }
};
class FakePolkit : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.PolicyKit1.Authority")
public:
    bool agrees = false;
public Q_SLOTS:
    Authorization CheckAuthorization(const PolkitSubject &subject, const QString &action, const QMap<QString, QString> &, uint flags, const QString &)
    {
        s_calls.add(u"CheckAuthorization %1 %2 %3"_s.arg(subject.kind, action).arg(flags));
        return {agrees, false, {}};
    }
};

/** A main window of KDE has these two interfaces, among others. */
class FakeWidget : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.qtproject.Qt.QWidget")
    Q_PROPERTY(bool windowModified MEMBER modified)
public:
    explicit FakeWidget(QObject *parent)
        : QDBusAbstractAdaptor(parent)
    {
    }
    bool modified = true;
};
class FakeMainWindowInterface : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.KMainWindow")
public:
    explicit FakeMainWindowInterface(QObject *parent)
        : QDBusAbstractAdaptor(parent)
    {
    }
    QStringList known{u"file_save"_s};
    FakeWidget *widget = nullptr;
    bool saves = true;
public Q_SLOTS:
    QStringList actions()
    {
        return known;
    }
    bool activateAction(const QString &action)
    {
        s_calls.add(action);
        if (saves) {
            widget->modified = false;
        }
        return true;
    }
};

class FakeWindows : public Windows
{
    Q_OBJECT
public:
    bool available = true;
    QList<Window> windows;
    QStringList stubborn; ///< those that do not close

    bool isAvailable() const override
    {
        return available;
    }
    QList<Window> list() const override
    {
        return windows;
    }
    void close(const QString &id) override
    {
        s_calls.add(u"close "_s + id);
        if (!stubborn.contains(id)) {
            QTimer::singleShot(0, this, [this, id] {
                remove(id);
            });
        }
    }
    void activate(const QString &id) override
    {
        s_calls.add(u"activate "_s + id);
    }
    void add(const Window &window)
    {
        windows << window;
        Q_EMIT changed();
    }
    void remove(const QString &id)
    {
        windows.removeIf([&id](const Window &one) {
            return one.id == id;
        });
        Q_EMIT changed();
    }
};

/** On buses of its own, with processes of its own: nothing here can end the session that runs it. */
class ShutdownTest : public QObject
{
    Q_OBJECT

    QProcess m_daemon;
    QString m_address;
    QTemporaryDir m_folder;
    QThread m_services;
    FakeSessionServer m_server;
    FakeSessionServerApp m_serverApp;
    FakeKWin m_kwin;
    std::unique_ptr<FakeLogind> m_logind;
    std::unique_ptr<FakePolkit> m_polkit;
    std::unique_ptr<FakeWindows> m_windows;
    std::unique_ptr<Shutdown> m_shutdown;

    QDBusConnection service()
    {
        return QDBusConnection::connectToBus(m_address, u"service"_s);
    }
    QDBusConnection client()
    {
        return QDBusConnection::connectToBus(m_address, u"client"_s);
    }
    int stateOf(int row)
    {
        return m_shutdown->apps()->index(row).data(Apps::StateRole).toInt();
    }
    static bool runs(QProcess &process)
    {
        return process.state() == QProcess::Running && !process.waitForFinished(10);
    }

private Q_SLOTS:
    void initTestCase()
    {
        const QString program = QStandardPaths::findExecutable(u"dbus-daemon"_s);
        if (program.isEmpty()) {
            QSKIP("There is no dbus-daemon");
        }
        // Nor the scripts nor the configuration of whoever runs it.
        qputenv("XDG_CONFIG_HOME", QFile::encodeName(m_folder.filePath(u"config"_s)));
        qputenv("XDG_CONFIG_DIRS", QFile::encodeName(m_folder.filePath(u"xdg"_s)));
        QVERIFY(QDir(m_folder.path()).mkpath(u"config"_s));
        m_daemon.start(program, {u"--session"_s, u"--nofork"_s, u"--print-address"_s});
        QVERIFY(m_daemon.waitForReadyRead());
        m_address = QString::fromUtf8(m_daemon.readLine().trimmed());
        qDBusRegisterMetaType<Inhibition>();
        qDBusRegisterMetaType<QList<Inhibition>>();
        qDBusRegisterMetaType<QMap<QString, QString>>();
        qDBusRegisterMetaType<Authorization>();
        qDBusRegisterMetaType<PolkitSubject>();
        for (QObject *fake : std::initializer_list<QObject *>{&m_server, &m_serverApp, &m_kwin}) {
            fake->moveToThread(&m_services);
        }
        m_services.start();
        const auto slots_ = QDBusConnection::ExportAllSlots;
        QVERIFY(service().registerObject(u"/KSMServer"_s, &m_server, slots_));
        QVERIFY(service().registerObject(u"/MainApplication"_s, &m_serverApp, slots_));
        QVERIFY(service().registerObject(u"/Session"_s, &m_kwin, slots_));
        for (const QString &name : {u"org.kde.ksmserver"_s, u"org.kde.KWin"_s, u"org.freedesktop.login1"_s, u"org.freedesktop.PolicyKit1"_s}) {
            QVERIFY(service().registerService(name));
        }
    }

    void init()
    {
        s_calls.clear();
        m_server.agrees = m_kwin.agrees = true;
        m_logind = std::make_unique<FakeLogind>();
        m_polkit = std::make_unique<FakePolkit>();
        m_logind->moveToThread(&m_services);
        m_polkit->moveToThread(&m_services);
        QVERIFY(service().registerObject(u"/org/freedesktop/login1"_s, m_logind.get(), QDBusConnection::ExportAllSlots));
        QVERIFY(service().registerObject(u"/org/freedesktop/PolicyKit1/Authority"_s, m_polkit.get(), QDBusConnection::ExportAllSlots));
        m_windows = std::make_unique<FakeWindows>();
        // The saver of the test writes down that it has been called, as the others do.
        const QString saver = m_folder.filePath(u"saver"_s);
        QFile file(saver);
        QVERIFY(file.open(QFile::WriteOnly | QFile::Truncate));
        file.write("#!/bin/sh\necho saved >>" + QFile::encodeName(m_folder.filePath(u"saved"_s)) + '\n');
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QFile::remove(m_folder.filePath(u"saved"_s));
        m_shutdown = std::make_unique<Shutdown>(m_windows.get(), client(), client(), Shutdown::Settings{.saver = saver, .quiet = 300ms});
        m_shutdown->apps()->patience = 400ms;
        m_shutdown->apps()->mercy = 300ms;
    }

    void cleanup()
    {
        m_shutdown.reset();
        m_windows.reset();
        service().unregisterObject(u"/org/freedesktop/login1"_s);
        service().unregisterObject(u"/org/freedesktop/PolicyKit1/Authority"_s);
    }

    void cleanupTestCase()
    {
        QDBusConnection::disconnectFromBus(u"client"_s);
        QDBusConnection::disconnectFromBus(u"service"_s);
        m_daemon.kill();
        m_daemon.waitForFinished();
        m_services.quit();
        m_services.wait();
    }

    void inOrder_data()
    {
        QTest::addColumn<int>("action");
        QTest::addColumn<QStringList>("last");
        QTest::newRow("sign out") << int(Shutdown::SignOut) << QStringList();
        QTest::newRow("restart") << int(Shutdown::Restart) << QStringList{u"Reboot 1"_s};
        QTest::newRow("shut down") << int(Shutdown::ShutDown) << QStringList{u"PowerOff 1"_s};
    }
    void inOrder()
    {
        QFETCH(int, action);
        QFETCH(QStringList, last);
        QProcess app;
        app.start(u"sleep"_s, {u"60"_s});
        QVERIFY(app.waitForStarted());
        m_windows->add({.id = u"a"_s, .pid = app.processId(), .title = u"One"_s});
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        QSignalSpy changed(m_shutdown.get(), &Shutdown::changed);
        connect(m_shutdown.get(), &Shutdown::changed, this, [this] {
            QCOMPARE(m_shutdown->view(), Shutdown::Hidden); // nothing to show if they close soon
        });
        action == Shutdown::SignOut ? m_shutdown->logout() : action == Shutdown::Restart ? m_shutdown->logoutAndReboot() : m_shutdown->logoutAndShutdown();
        QVERIFY(finished.wait());
        QCOMPARE(s_calls.all(), QStringList({u"closeSession"_s, u"close a"_s, u"ksmserver quit"_s, u"kwin quit"_s}) + last);
        QVERIFY(QFile::exists(m_folder.filePath(u"saved"_s)));
        QVERIFY(runs(app)); // it has only been asked
        app.kill();
        app.waitForFinished();
    }

    void anApplicationOfX11Cancels()
    {
        m_server.agrees = false;
        m_windows->add({.id = u"a"_s, .pid = 4000000});
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logout();
        QVERIFY(finished.wait());
        QCOMPARE(s_calls.all(), QStringList{u"closeSession"_s});
        QCOMPARE(m_shutdown->action(), Shutdown::Nothing);
    }

    void withoutTheListKWinCloses()
    {
        m_windows->available = false;
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logout();
        QVERIFY(finished.wait());
        QCOMPARE(s_calls.all(), QStringList({u"closeSession"_s, u"closeWaylandWindows"_s, u"ksmserver quit"_s, u"kwin quit"_s}));
        s_calls.clear();
        m_kwin.agrees = false;
        m_shutdown = std::make_unique<Shutdown>(m_windows.get(), client(), client(), Shutdown::Settings{});
        QSignalSpy again(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logout();
        QVERIFY(again.wait());
        QTRY_COMPARE(s_calls.all(), QStringList({u"closeSession"_s, u"closeWaylandWindows"_s, u"resetLogout"_s}));
    }

    void itWaitsAsLongAsItTakes()
    {
        m_windows->stubborn = {u"a"_s};
        m_windows->add({.id = u"a"_s, .pid = 4000001, .application = u"notes"_s, .title = u"Report - 2 * — Notes"_s});
        m_windows->add({.id = u"b"_s, .pid = 4000002});
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logoutAndShutdown();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        QCOMPARE(m_shutdown->apps()->count(), 1);
        QCOMPARE(m_shutdown->apps()->index(0).data(Apps::TitleRole).toString(), u"Report - 2"_s);
        QTRY_COMPARE(stateOf(0), int(Apps::Open));
        // Its dialog is not another application, although it is of another process.
        m_windows->add({.id = u"d"_s, .pid = 4000003, .parent = u"a"_s});
        QCOMPARE(m_shutdown->apps()->count(), 1);
        QCOMPARE(stateOf(0), int(Apps::Asking));
        // KWin says that it is frozen.
        m_windows->remove(u"d"_s);
        m_windows->add({.id = u"w"_s, .pid = 4000004, .parent = u"a"_s, .notResponding = 4000001});
        QCOMPARE(stateOf(0), int(Apps::NotResponding));
        m_windows->remove(u"w"_s);
        QCOMPARE(stateOf(0), int(Apps::Open));
        m_windows->add({.id = u"e"_s, .pid = 4000001, .parent = u"a"_s, .notResponding = 4000001});
        QCOMPARE(m_shutdown->apps()->count(), 1);
        QCOMPARE(stateOf(0), int(Apps::NotResponding));
        m_windows->remove(u"e"_s);
        QCOMPARE(stateOf(0), int(Apps::Open));
        QVERIFY(finished.isEmpty());
        // It is asked again only if the user says so.
        s_calls.clear();
        m_shutdown->apps()->close(4000001);
        QCOMPARE(s_calls.all(), QStringList{u"close a"_s});
        QCOMPARE(stateOf(0), int(Apps::Closing));
        // A second request, as when pressing the button of the computer twice, does not start it again.
        m_shutdown->logoutAndShutdown();
        m_windows->remove(u"a"_s);
        QVERIFY(finished.wait());
        QCOMPARE(s_calls.all().last(), u"PowerOff 1"_s);
        QCOMPARE(s_calls.all().count(u"closeSession"_s), 0);
    }

    void cancel()
    {
        m_windows->stubborn = {u"a"_s};
        m_windows->add({.id = u"a"_s, .pid = 4000001});
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logout();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        m_shutdown->cancel();
        QCOMPARE(finished.size(), 1);
        QCOMPARE(m_shutdown->view(), Shutdown::Hidden);
        m_windows->remove(u"a"_s);
        QTest::qWait(400);
        QCOMPARE(s_calls.all(), QStringList({u"closeSession"_s, u"close a"_s, u"resetLogout"_s}));
    }

    void visit()
    {
        m_windows->stubborn = {u"a"_s, u"b"_s};
        m_windows->add({.id = u"a"_s, .pid = 4000001});
        m_windows->add({.id = u"d"_s, .pid = 4000001, .parent = u"a"_s});
        m_windows->add({.id = u"b"_s, .pid = 4000002});
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logout();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        m_shutdown->visit(4000001);
        QCOMPARE(m_shutdown->view(), Shutdown::Visiting);
        QCOMPARE(s_calls.all().last(), u"activate d"_s); // where the question is
        // Back by itself when it closes.
        m_windows->remove(u"d"_s);
        m_windows->remove(u"a"_s);
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        // If it is still open when coming back, it is asked again.
        QTRY_COMPARE(stateOf(0), int(Apps::Open));
        m_shutdown->visit(4000002);
        s_calls.clear();
        m_shutdown->resume();
        QCOMPARE(m_shutdown->view(), Shutdown::Everything);
        QTRY_COMPARE(s_calls.all(), QStringList{u"close b"_s});
        m_windows->remove(u"b"_s);
        QVERIFY(finished.wait());
    }

    void force()
    {
        // One that ends when it is asked, and another that does not listen.
        QProcess good, deaf;
        good.start(u"sleep"_s, {u"60"_s});
        deaf.start(u"sh"_s, {u"-c"_s, u"trap '' TERM; echo ready; while :; do sleep 0.1; done"_s});
        QVERIFY(good.waitForStarted() && deaf.waitForReadyRead());
        m_windows->stubborn = {u"a"_s, u"b"_s};
        m_windows->add({.id = u"a"_s, .pid = good.processId()});
        m_windows->add({.id = u"b"_s, .pid = deaf.processId()});
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logout();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);

        m_shutdown->apps()->end(good.processId());
        QCOMPARE(stateOf(0), int(Apps::Ending));
        QVERIFY(good.waitForFinished(2000));
        QCOMPARE(good.exitCode(), SIGTERM);
        m_windows->remove(u"a"_s);
        QVERIFY(runs(deaf)); // the others are left alone

        m_shutdown->force();
        QTRY_VERIFY(deaf.state() == QProcess::NotRunning); // it is not asked twice
        QCOMPARE(deaf.exitCode(), SIGKILL);
        m_windows->remove(u"b"_s);
        QVERIFY(finished.wait(4000));
        QCOMPARE(s_calls.all().last(), u"kwin quit"_s);
    }

    void theSystemDoesNotLet()
    {
        m_logind->inhibitions = {{u"shutdown:sleep"_s, u"Updater"_s, u"Installing"_s, u"block"_s, 0, 1},
                                 {u"shutdown"_s, u"Polite"_s, u"Only a moment"_s, u"delay"_s, 0, 1},
                                 {u"sleep"_s, u"Player"_s, u"Film"_s, u"block"_s, 0, 1}};
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logoutAndShutdown();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        QCOMPARE(m_shutdown->inhibitors()->count(), 1);
        QCOMPARE(m_shutdown->inhibitors()->index(0).data(Inhibitors::WhoRole).toString(), u"Updater"_s);

        // Without the password, everything goes on as it was.
        s_calls.clear();
        m_shutdown->force();
        QCOMPARE(m_shutdown->view(), Shutdown::Hidden); // or the question would be behind
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        QCOMPARE(s_calls.all(), QStringList{u"CheckAuthorization system-bus-name org.freedesktop.login1.power-off-ignore-inhibit 1"_s});
        QVERIFY(finished.isEmpty());
        // With it, it does not wait.
        m_polkit->agrees = true;
        m_shutdown->force();
        QVERIFY(finished.wait());
        QCOMPARE(s_calls.all().last(), u"PowerOffWithFlags 16"_s);
    }

    void theSystemFinishes()
    {
        m_logind->inhibitions = {{u"shutdown"_s, u"Updater"_s, u"Installing"_s, u"block"_s, 0, 1}};
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logoutAndReboot();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        m_logind->inhibitions.clear();
        QVERIFY(finished.wait());
        QCOMPARE(s_calls.all().last(), u"Reboot 1"_s);
    }

    void signingOutDoesNotWaitForTheSystem()
    {
        m_logind->inhibitions = {{u"shutdown"_s, u"Updater"_s, u"Installing"_s, u"block"_s, 0, 1}};
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        m_shutdown->logout();
        QVERIFY(finished.wait());
    }

    void saves_data()
    {
        QTest::addColumn<QStringList>("actions");
        QTest::addColumn<QString>("used");
        QTest::newRow("one document") << QStringList{u"file_new"_s, u"file_save"_s} << u"file_save"_s;
        QTest::newRow("several") << QStringList{u"file_save"_s, u"file_save_all"_s} << u"file_save_all"_s;
    }
    void saves()
    {
        QFETCH(QStringList, actions);
        QFETCH(QString, used);
        QObject window;
        auto widget = new FakeWidget(&window);
        auto main = new FakeMainWindowInterface(&window);
        main->widget = widget;
        main->known = actions;
        QVERIFY(service().registerObject(u"/fake/MainWindow_1"_s, &window, QDBusConnection::ExportAdaptors));
        const QString name = u"org.example.fake-"_s + QString::number(QCoreApplication::applicationPid());
        QVERIFY(service().registerService(name));
        const auto leave = qScopeGuard([&] {
            service().unregisterService(name);
            service().unregisterObject(u"/fake/MainWindow_1"_s);
        });

        const qint64 pid = QCoreApplication::applicationPid();
        m_windows->add({.id = u"a"_s, .pid = pid, .application = u"org.example.fake"_s});
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        QSignalSpy needsUser(m_shutdown->apps(), &Apps::needsUser);
        m_shutdown->logout();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        // It is not asked to close: it would ask whether to save.
        QTRY_COMPARE(stateOf(0), int(Apps::Unsaved));
        QCOMPARE(m_shutdown->apps()->savable(), 1);
        QVERIFY(!s_calls.all().contains(u"close a"_s));

        // A new document opens a dialog that asks for its name: the user is taken there.
        main->saves = false;
        m_shutdown->apps()->save(pid);
        QCOMPARE(stateOf(0), int(Apps::Saving));
        QTRY_COMPARE_WITH_TIMEOUT(needsUser.size(), 1, 8000);
        QCOMPARE(m_shutdown->view(), Shutdown::Visiting);
        QCOMPARE(m_shutdown->visited(), u"org.example.fake"_s);
        m_shutdown->resume();
        QTRY_COMPARE(stateOf(0), int(Apps::Unsaved));

        main->saves = true;
        s_calls.clear();
        m_shutdown->apps()->save(pid);
        QVERIFY(finished.wait());
        QCOMPARE(s_calls.all().mid(0, 2), QStringList({used, u"close a"_s}));
    }

    void pages()
    {
        m_windows->stubborn = {u"a"_s};
        QProcess app;
        app.start(u"sleep"_s, {u"60"_s});
        QVERIFY(app.waitForStarted());
        m_windows->add({.id = u"a"_s, .pid = app.processId(), .title = u"Report"_s});
        QTest::failOnWarning();
        const Screens screens(m_shutdown.get());
        QSignalSpy finished(m_shutdown.get(), &Shutdown::finished);
        const auto view = [] {
            for (QWindow *window : QGuiApplication::allWindows()) {
                if (auto quick = qobject_cast<QQuickView *>(window); quick && quick->isVisible()) {
                    return quick;
                }
            }
            return static_cast<QQuickView *>(nullptr);
        };
        const auto item = [&view](const char *name) {
            // What a Repeater makes is not a child of anything, except on screen.
            const auto find = [name](auto &&find, QQuickItem *where) -> QQuickItem * {
                if (where->objectName() == QLatin1StringView(name)) {
                    return where;
                }
                for (QQuickItem *child : where->childItems()) {
                    if (QQuickItem *found = find(find, child)) {
                        return found;
                    }
                }
                return nullptr;
            };
            return find(find, view()->rootObject());
        };
        m_shutdown->logoutAndShutdown();
        QTRY_VERIFY(view());
        QTRY_COMPARE(stateOf(0), int(Apps::Open));
        QCOMPARE(item("heading")->property("text").toString(), u"Closing 1 application and shutting down"_s);
        QVERIFY(item("cancel")->hasActiveFocus()); // the only one that loses nothing
        QVERIFY(!item("save")->isVisible());

        QMetaObject::invokeMethod(item("visit"), "click");
        QTRY_VERIFY(view() && item("resume"));
        QCOMPARE(m_shutdown->view(), Shutdown::Visiting);
        QMetaObject::invokeMethod(item("resume"), "click");
        QTRY_VERIFY(view() && item("end"));

        // By force only the second time.
        QMetaObject::invokeMethod(item("end"), "click");
        QVERIFY(item("end")->property("sure").toBool());
        QVERIFY(runs(app));
        QMetaObject::invokeMethod(item("end"), "click");
        QVERIFY(app.waitForFinished(2000));
        m_windows->remove(u"a"_s);
        QVERIFY(finished.wait());
        // It stays on screen until the session is over.
        QVERIFY(view());
        QCOMPARE(item("heading")->property("text").toString(), u"Shutting down"_s);
    }

    /** SHUTDOWNTEST_SHOTS=<folder> saves a picture of each page, with LANGUAGE for the language. */
    void pictures()
    {
        const QString folder = qEnvironmentVariable("SHUTDOWNTEST_SHOTS");
        if (folder.isEmpty()) {
            QSKIP("Only with SHUTDOWNTEST_SHOTS");
        }
        KLocalizedString::addDomainLocaleDir("merlos_shutdown", QCoreApplication::applicationDirPath() + u"/../locale"_s);
        KLocalizedString::setApplicationDomain("merlos_shutdown");
        const Screens screens(m_shutdown.get());
        const auto shot = [&folder](const QString &name) {
            for (QWindow *window : QGuiApplication::allWindows()) {
                if (auto quick = qobject_cast<QQuickView *>(window); quick && quick->isVisible()) {
                    if (name != "bar"_L1) {
                        quick->resize(1600, 900);
                    }
                    QTest::qWait(300);
                    QVERIFY(quick->grabWindow().save(folder + u'/' + name + u".png"_s));
                    return;
                }
            }
            QFAIL("There is nothing on screen");
        };
        // A main window with changes, as those of KDE.
        QObject window;
        auto widget = new FakeWidget(&window);
        auto main = new FakeMainWindowInterface(&window);
        main->widget = widget;
        QVERIFY(service().registerObject(u"/kate/MainWindow_1"_s, &window, QDBusConnection::ExportAdaptors));
        const QString name = u"org.kde.kate-"_s + QString::number(QCoreApplication::applicationPid());
        QVERIFY(service().registerService(name));
        m_windows->stubborn = {u"b"_s, u"c"_s, u"d"_s};
        m_windows->add({.id = u"a"_s, .pid = QCoreApplication::applicationPid(), .application = u"org.kde.kate"_s, .title = u"Presupuesto.md"_s});
        m_windows->add({.id = u"b"_s, .pid = 4000002, .application = u"org.kde.spectacle"_s, .title = u"Captura sin guardar"_s});
        m_windows->add({.id = u"bd"_s, .pid = 4000002, .parent = u"b"_s});
        m_windows->add({.id = u"c"_s, .pid = 4000003, .application = u"org.kde.dolphin"_s, .title = u"Descargas"_s});
        m_windows->add({.id = u"d"_s, .pid = 4000004, .application = u"org.kde.kwrite"_s, .title = u"Notas"_s});
        m_windows->add({.id = u"dw"_s, .pid = 4000005, .parent = u"d"_s, .notResponding = 4000004});
        m_shutdown->logoutAndShutdown();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        QTest::qWait(500);
        shot(u"list"_s);
        m_shutdown->visit(4000002);
        shot(u"bar"_s);
        m_shutdown->cancel();
        service().unregisterService(name);
        service().unregisterObject(u"/kate/MainWindow_1"_s);
        for (const QString &id : {u"a"_s, u"b"_s, u"bd"_s, u"c"_s, u"d"_s, u"dw"_s}) {
            m_windows->remove(id);
        }
        m_logind->inhibitions = {{u"shutdown"_s, u"rpm-ostree"_s, u"Instalando una actualización"_s, u"block"_s, 0, 1}};
        m_shutdown->logoutAndReboot();
        QTRY_COMPARE(m_shutdown->view(), Shutdown::Everything);
        shot(u"system"_s);
    }
};

QTEST_MAIN(ShutdownTest)
#include "shutdowntest.moc"
