#include "sharing.h"
#include "folder.h"

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QCursor>
#include <QDBusConnection>
#include <QDBusContext>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

#include <crypt.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

/** Only pretends to be firewalld. It lives in another thread, because the service waits for its answers. */
class FakeFirewall : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.fedoraproject.FirewallD1.zone")

public:
    QStringList open;

public Q_SLOTS:
    Q_SCRIPTABLE QString getZoneOfInterface(const QString &)
    {
        return u"home"_s;
    }
    Q_SCRIPTABLE QString addRichRule(const QString &zone, const QString &rule, int)
    {
        if (open.contains(rule)) {
            sendErrorReply(u"org.fedoraproject.FirewallD1.Exception"_s, u"ALREADY_ENABLED: '%1' already in '%2'"_s.arg(rule, zone));
        } else {
            open << rule;
        }
        return zone;
    }
    Q_SCRIPTABLE QString removeRichRule(const QString &zone, const QString &rule)
    {
        open.removeAll(rule);
        return zone;
    }
};

/** The service with folders of its own, invented people, and programs that only take note of what they are asked. */
class SharingTest : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_folder;
    QList<Person> m_people;
    QList<Group> m_groups;
    QList<Network> m_networks;
    QStringList m_calls;
    QMap<QString, QByteArray> m_samba; ///< account → password; empty if it is disabled
    bool m_smbInUse = false;
    QProcess m_bus;

    QString at(const QString &path) const
    {
        return m_folder->filePath(path);
    }

    static QByteArray hash(const QByteArray &password)
    {
        return crypt(password.constData(), "$6$salt$");
    }

    std::unique_ptr<Sharing> service()
    {
        const auto run = [this](const QString &program, const QStringList &arguments, const QByteArray &input, QByteArray *output) {
            Q_UNUSED(output)
            m_calls << program + u' ' + arguments.join(u' ');
            const QString last = arguments.last();
            if (program == "pdbedit"_L1) {
                return m_samba.contains(last);
            }
            if (program == "smbpasswd"_L1 && arguments.contains("-a"_L1)) {
                m_samba[last] = input.split('\n').value(1);
            } else if (program == "smbpasswd"_L1 && arguments.first() == "-d"_L1) {
                m_samba[last].clear();
            } else if (program == "smbpasswd"_L1 && arguments.first() == "-x"_L1) {
                m_samba.remove(last);
            }
            if (program == "testparm"_L1) {
                return arguments.contains("--section-name=by hand"_L1);
            }
            if (arguments.contains("is-active"_L1) || arguments.contains("is-enabled"_L1)) {
                return m_smbInUse;
            }
            return true;
        };
        const auto people = [this] {
            return m_people;
        };
        const auto groups = [this](const QList<Person> &) {
            return m_groups;
        };
        return std::make_unique<Sharing>(Places{at(u"state"_s), at(u"run"_s), at(u"samba"_s), at(u"shadow"_s), at(u"group"_s)}, run, people, groups, [this] {
            return m_networks;
        });
    }

    QByteArray read(const QString &file) const
    {
        QFile content(at(file));
        return content.open(QIODevice::ReadOnly) ? content.readAll() : QByteArray();
    }
    QString configuration() const
    {
        return QString::fromUtf8(read(u"samba/plasmacenter-shares.conf"_s));
    }
    QString section(const QString &name) const
    {
        return configuration().section("\n["_L1 + name + "]\n"_L1, 1).section("\n["_L1, 0, 0);
    }
    QStringList waiting() const
    {
        return QDir(at(u"run/waiting"_s)).entryList(QDir::Files);
    }

private Q_SLOTS:
    /** A system bus of its own: the firewall of the computer that runs it is never touched. */
    void initTestCase()
    {
        qputenv("DBUS_SYSTEM_BUS_ADDRESS", "unix:path=/nonexistent");
        if (const QString program = QStandardPaths::findExecutable(u"dbus-daemon"_s); !program.isEmpty()) {
            m_bus.start(program, {u"--session"_s, u"--nofork"_s, u"--print-address"_s});
            QVERIFY(m_bus.waitForReadyRead());
            qputenv("DBUS_SYSTEM_BUS_ADDRESS", m_bus.readLine().trimmed());
        }
    }

    void cleanupTestCase()
    {
        m_bus.kill();
        m_bus.waitForFinished();
    }

    void init()
    {
        // A home of the people of the test has to be where the data usually is.
        m_folder = std::make_unique<QTemporaryDir>();
        // As root, the service looks at the folders as the people of the test, who are not.
        QVERIFY(QFile::setPermissions(m_folder->path(), QFile::Permissions(0x7755)));
        for (const auto &folder : {u"state"_s, u"run"_s, u"samba"_s, u"home/ana/Fotos"_s, u"home/ana/Música"_s, u"home/ana/.ssh/keys"_s, u"home/luis/Docs"_s}) {
            QVERIFY(QDir(m_folder->path()).mkpath(folder));
        }
        QFile smb(at(u"samba/smb.conf"_s));
        QVERIFY(smb.open(QIODevice::WriteOnly));
        smb.write("[global]\n\tworkgroup = SAMBA\n[homes]\n\tbrowseable = no");
        m_people = {{u"ana"_s, u"Ana"_s, 1000, 1000, at(u"home/ana"_s), hash("uno")},
                    {u"luis"_s, u"Luis"_s, 1001, 1001, at(u"home/luis"_s), hash("dos")},
                    {u"eva"_s, u"Eva"_s, 1002, 1002, at(u"home/eva"_s), {}}};
        m_groups = {{u"ana"_s, 1000, {u"ana"_s}}, {u"family"_s, 1100, {u"ana"_s, u"luis"_s}}, {u"wheel"_s, 10, {u"ana"_s}}};
        m_networks.clear();
        m_calls.clear();
        m_samba.clear();
        m_smbInUse = false;
    }

    void refusals_data()
    {
        QTest::addColumn<QString>("folder");
        QTest::addColumn<QString>("expected");
        QTest::newRow("home") << u"home/ana"_s << u"home"_s;
        QTest::newRow("above the homes") << u"home"_s << u"system"_s;
        QTest::newRow("hidden") << u"home/ana/.ssh"_s << u"hidden"_s;
        QTest::newRow("inside a hidden one") << u"home/ana/.ssh/keys"_s << u"hidden"_s;
        QTest::newRow("missing") << u"home/ana/nothing"_s << u"missing"_s;
        QTest::newRow("in a home") << u"home/ana/Fotos"_s << QString();
    }
    void refusals()
    {
        QFETCH(QString, folder);
        // Only the homes are looked at: the folder of the test is not in /home.
        const QString refusal = Shares::refusal(at(folder), {at(u"home/ana"_s)});
        QTEST(refusal, "expected");
    }
    void refusesSystemAndStrangePaths()
    {
        QCOMPARE(Shares::refusal(u"/"_s, {}), u"system"_s);
        QCOMPARE(Shares::refusal(u"/etc"_s, {}), u"system"_s);
        QCOMPARE(Shares::refusal(u"/home"_s, {}), u"system"_s);
        for (const auto &name : {u"100%u"_s, u"a\"b"_s, u"a\\"_s, u"a\n[global]"_s, u"end "_s}) {
            QVERIFY(QDir(at(u"home/ana"_s)).mkdir(name));
            QCOMPARE(Shares::refusal(at(u"home/ana/"_s + name), {at(u"home/ana"_s)}), u"characters"_s);
        }
    }

    void names()
    {
        QCOMPARE(Shares::nameProblem(u"Fotos de Ñoño (2026)"_s), QString());
        QCOMPARE(Shares::nameProblem(u" "_s), u"empty"_s);
        QCOMPARE(Shares::nameProblem(u"Homes"_s), u"reserved"_s);
        QCOMPARE(Shares::nameProblem(QString(81, u'a')), u"long"_s);
        for (const auto &name : {u"a]\n[global"_s, u"a/b"_s, u"%u"_s, u"IPC$"_s, u"a;b"_s, u" a"_s}) {
            QCOMPARE(Shares::nameProblem(name), u"characters"_s);
        }
        QCOMPARE(Shares::suggestedName(u"/home/ana/C#: notes"_s, {}), u"C notes"_s);
        QCOMPARE(Shares::suggestedName(u"/home/ana/Fotos"_s, {u"fotos"_s, u"Fotos 2"_s}), u"Fotos 3"_s);
        QCOMPARE(Shares::suggestedName(u"/home/ana/$$"_s, {}), u"Folder"_s);
        // A plus, an at sign or an ampersand would make it a group.
        QVERIFY(Shares::isAccountName(u"ana.b-c_1"_s));
        for (const auto &name : {u"@users"_s, u"+wheel"_s, u"&x"_s, u"ana luis"_s, u"ana,luis"_s, u"%U"_s, u"ana\n"_s, QString()}) {
            QVERIFY2(!Shares::isAccountName(name), qPrintable(name));
        }
        QVERIFY(!Shares::isAccess({{u"ana"_s, u"full"_s}}));
    }

    void sharesAndStops()
    {
        const auto sharing = service();
        const Person ana = m_people.first();
        QCOMPARE(sharing->share(ana, at(u"home/ana/Fotos"_s), u"Fotos de casa"_s, {{u"luis"_s, u"read"_s}}), QString());

        QVERIFY(read(u"samba/smb.conf"_s).startsWith("[global]\n\tworkgroup = SAMBA\n[homes]\n\tbrowseable = no\n"));
        QCOMPARE(read(u"samba/smb.conf"_s).count("include = "), 1);
        const QString share = section(u"Fotos de casa"_s);
        QVERIFY2(share.contains("path = "_L1 + at(u"home/ana/Fotos"_s) + u'\n'), qPrintable(configuration()));
        QVERIFY(share.contains("force user = ana\n"_L1));
        QVERIFY(share.contains("valid users = ana luis\n"_L1));
        QVERIFY(share.contains("read only = yes\n"_L1));
        QVERIFY(share.contains("write list = ana\n"_L1));
        QVERIFY(share.contains("guest ok = no\n"_L1));
        // The homes of the example configuration must not be opened as well.
        QVERIFY(section(u"homes"_s).contains("available = no"_L1));
        QVERIFY(m_calls.contains("systemctl --quiet start smb.service"_L1));
        QCOMPARE(waiting(), QStringList({u"ana"_s, u"luis"_s}));

        // It is the same after starting again.
        const QString before = configuration();
        const auto again = service();
        again->apply();
        QCOMPARE(configuration(), before);
        QCOMPARE(again->shares(), sharing->shares());

        // Changing it does not leave two.
        QCOMPARE(sharing->share(ana, at(u"home/ana/Fotos"_s), u"Todo"_s, {{u"*"_s, u"write"_s}}), QString());
        QCOMPARE(sharing->shares().size(), 1);
        QVERIFY(section(u"Todo"_s).contains("read only = no"_L1));
        QVERIFY(!section(u"Todo"_s).contains("valid users"_L1));
        QVERIFY(m_calls.contains("smbcontrol smbd close-share Fotos de casa"_L1));

        m_calls.clear();
        QCOMPARE(sharing->unshare(m_people[1], at(u"home/ana/Fotos"_s)), u"Folder.missing"_s); // it is not theirs
        QCOMPARE(sharing->unshare(ana, at(u"home/ana/Fotos"_s)), QString());
        QVERIFY(sharing->shares().isEmpty());
        QVERIFY(waiting().isEmpty());
        QVERIFY(!sharing->isNeeded());
        QVERIFY(m_calls.contains("systemctl --quiet stop wsdd.service smb.service"_L1));
    }

    void rejects()
    {
        const auto sharing = service();
        const Person ana = m_people.first();
        const QString fotos = at(u"home/ana/Fotos"_s);
        QCOMPARE(sharing->share(ana, at(u"home/ana/.ssh"_s), u"x"_s, {}), u"Folder.hidden"_s);
        QCOMPARE(sharing->share(ana, fotos, u"a]b"_s, {}), u"Name.characters"_s);
        QCOMPARE(sharing->share(ana, fotos, u"by hand"_s, {}), u"Name.taken"_s);
        QCOMPARE(sharing->share(ana, fotos, u"x"_s, {{u"nobody"_s, u"read"_s}}), u"Access"_s);
        QCOMPARE(sharing->share(ana, fotos, u"x"_s, {{u"luis"_s, u"all"_s}}), u"Access"_s);
        // Nor what they cannot open themselves.
        QVERIFY(QDir(m_folder->path()).mkpath(u"home/ana/Closed"_s));
        QVERIFY(QFile::setPermissions(at(u"home/ana/Closed"_s), QFile::WriteOwner));
        QCOMPARE(sharing->share(ana, at(u"home/ana/Closed"_s), u"x"_s, {}), u"Folder.missing"_s);
        // A link does not hide where it goes.
        QVERIFY(QFile::link(at(u"home/ana/.ssh"_s), at(u"home/ana/link"_s)));
        QCOMPARE(sharing->share(ana, at(u"home/ana/link"_s), u"x"_s, {}), u"Folder.hidden"_s);
        QVERIFY(sharing->shares().isEmpty());
        QVERIFY(configuration().isEmpty());

        QCOMPARE(sharing->share(ana, fotos, u"Cosas"_s, {}), QString());
        QCOMPARE(sharing->share(m_people[1], at(u"home/luis/Docs"_s), u"cosas"_s, {}), u"Name.taken"_s);
    }

    void leavesAloneTheSambaThatWasInUse()
    {
        m_smbInUse = true;
        m_samba[u"ana"_s] = "old";
        const auto sharing = service();
        QCOMPARE(sharing->share(m_people.first(), at(u"home/ana/Fotos"_s), u"Fotos"_s, {}), QString());
        QVERIFY(!configuration().contains("[global]"_L1));
        QVERIFY(!configuration().contains("[homes]"_L1));
        QCOMPARE(sharing->unshare(m_people.first(), at(u"home/ana/Fotos"_s)), QString());
        QVERIFY(!m_calls.contains("systemctl --quiet stop wsdd.service smb.service"_L1));
        QVERIFY(m_samba.contains(u"ana"_s));
    }

    void passwords()
    {
        const auto sharing = service();
        const Person ana = m_people.first();
        // Of nobody, while there is nothing shared.
        sharing->receive(0, u"ana"_s, "uno");
        QVERIFY(m_samba.isEmpty());

        // The one that is typed to allow it is already the good one, but it is not saved until it is allowed.
        sharing->prepare(ana);
        QCOMPARE(waiting(), QStringList(u"ana"_s));
        sharing->receive(0, u"ana"_s, "uno");
        QVERIFY(m_samba.isEmpty());
        QCOMPARE(sharing->share(ana, at(u"home/ana/Fotos"_s), u"Fotos"_s, {{u"luis"_s, u"read"_s}}), QString());
        QCOMPARE(m_samba.value(u"ana"_s), "uno");
        QVERIFY(!m_samba.contains(u"luis"_s));

        // The others, when they sign in. A wrong one, or one that somebody else says, is of no use.
        sharing->receive(0, u"luis"_s, "wrong");
        sharing->receive(1000, u"luis"_s, "dos");
        QVERIFY(!m_samba.contains(u"luis"_s));
        sharing->receive(1001, u"luis"_s, "dos");
        QCOMPARE(m_samba.value(u"luis"_s), "dos");

        // Changed with an administrator: the old one stops working, until the new one is typed.
        m_people[1].hash = hash("tres");
        sharing->apply();
        QCOMPARE(m_samba.value(u"luis"_s), QByteArray());
        sharing->receive(0, u"luis"_s, "dos");
        QCOMPARE(m_samba.value(u"luis"_s), QByteArray());
        sharing->receive(0, u"luis"_s, "tres");
        QCOMPARE(m_samba.value(u"luis"_s), "tres");

        // Without access, it is not kept.
        QCOMPARE(sharing->share(ana, at(u"home/ana/Fotos"_s), u"Fotos"_s, {}), QString());
        QCOMPARE(m_samba.keys(), QStringList(u"ana"_s));

        // An account that is removed takes its folders away.
        m_people.removeFirst();
        sharing->apply();
        QVERIFY(m_samba.isEmpty());
        QVERIFY(sharing->shares().isEmpty());
    }

    void everyoneIncludesNewAccounts()
    {
        const auto sharing = service();
        QCOMPARE(sharing->share(m_people.first(), at(u"home/ana/Fotos"_s), u"Fotos"_s, {{u"*"_s, u"read"_s}}), QString());
        QCOMPARE(waiting(), QStringList({u"ana"_s, u"eva"_s, u"luis"_s}));
        m_people << Person{u"pau"_s, u"Pau"_s, 1003, 1003, at(u"home/pau"_s), hash("x")};
        sharing->apply();
        QVERIFY(waiting().contains("pau"_L1));
    }

    void groups()
    {
        const auto sharing = service();
        const Person ana = m_people.first();
        const QString fotos = at(u"home/ana/Fotos"_s);
        QCOMPARE(sharing->share(ana, fotos, u"Fotos"_s, {{u"@nobody"_s, u"read"_s}}), u"Access"_s);
        QCOMPARE(sharing->share(ana, fotos, u"Fotos"_s, {{u"@fam ily"_s, u"read"_s}}), u"Access"_s);
        QCOMPARE(sharing->share(ana, fotos, u"Fotos"_s, {{u"@family"_s, u"write"_s}}), QString());
        QVERIFY(section(u"Fotos"_s).contains("valid users = ana +family\n"_L1));
        QVERIFY(section(u"Fotos"_s).contains("write list = ana +family\n"_L1));
        QCOMPARE(waiting(), QStringList({u"ana"_s, u"luis"_s}));

        // The window offers those of people, and neither that of the system nor the one of each account.
        const auto info = QJsonDocument::fromJson(sharing->info(ana, fotos));
        QCOMPARE(info[u"groups"_s].toArray().size(), 1);
        QCOMPARE(info[u"groups"_s][0][u"name"_s].toString(), u"family"_s);

        // Whoever leaves the group is left without access, and without a password.
        sharing->receive(0, u"luis"_s, "dos");
        QVERIFY(m_samba.contains(u"luis"_s));
        m_groups[1].members = {u"ana"_s};
        sharing->apply();
        QVERIFY(!m_samba.contains(u"luis"_s));
        // And one without its group, too.
        m_groups.remove(1);
        sharing->apply();
        QVERIFY(!section(u"Fotos"_s).contains("family"_L1));
    }

    /** What the module of the sign-in sends. */
    void socket()
    {
        // The password is told by this same program, which is not root.
        m_people[0].uid = getuid();
        const auto sharing = service();
        QCOMPARE(sharing->share(m_people.first(), at(u"home/ana/Fotos"_s), u"Fotos"_s, {}), QString());
        const auto send = [this](const QByteArray &message) {
            QLocalSocket socket;
            socket.connectToServer(at(u"run/password"_s));
            QVERIFY(socket.waitForConnected());
            socket.write(message);
            socket.flush();
            socket.disconnectFromServer();
        };
        for (const QByteArray &wrong : {QByteArray(), "ana"_ba, QByteArray("ana\0", 4), QByteArray("ana\0uno", 7), QByteArray("ana\0uno\0x\0", 10)}) {
            send(wrong);
        }
        QTest::qWait(100);
        QVERIFY(m_samba.isEmpty());
        send(QByteArray("ana\0uno\0", 8));
        QTRY_COMPARE(m_samba.value(u"ana"_s), "uno");
    }

    void rulesOfTheFirewall()
    {
        QCOMPARE(Firewall::subnet(u"192.168.1.37"_s, 24), u"192.168.1.0/24"_s);
        QCOMPARE(Firewall::subnet(u"10.7.9.1"_s, 22), u"10.7.8.0/22"_s);
        QCOMPARE(Firewall::subnet(u"2a02:9130:1:2:3:4:5:6"_s, 64), u"2a02:9130:1:2::/64"_s);
        QCOMPARE(Firewall::subnet(u"nothing"_s, 24), QString());
        QCOMPARE(Firewall::subnet(u"1.2.3.4"_s, 0), QString()); // it would be all of them
        const Network network{.id = u"id"_s, .name = u"Casa"_s, .interface = u"eth0"_s, .subnets = {u"192.168.1.0/24"_s}, .cable = false, .router = {}};
        const QStringList rules = Firewall::rules(network, false);
        QCOMPARE(rules.size(), 3);
        QCOMPARE(rules.first(), uR"(rule family="ipv4" source address="192.168.1.0/24" port port="445" protocol="tcp" accept)"_s);
        QCOMPARE(Firewall::rules(network, true).size(), 6);
    }

    void routers()
    {
        QCOMPARE(Firewall::hardwareAddress(R"([{"dst":"192.168.1.1","lladdr":"AA:BB:CC:00:11:22","state":["REACHABLE"]}])"), u"aa:bb:cc:00:11:22"_s);
        QCOMPARE(Firewall::hardwareAddress(R"([{"dst":"192.168.1.1","state":["FAILED"]}])"), QString());
        QCOMPARE(Firewall::hardwareAddress("[]"), QString());
        QCOMPARE(Firewall::hardwareAddress({}), QString());
    }

    /** The same cable in another place is another network. */
    void networksAreAllowed()
    {
        const Network home{.id = u"1/aa"_s, .name = u"Cable"_s, .interface = u"eth0"_s, .subnets = {}, .cable = true, .router = u"aa"_s};
        const Network hotel{.id = u"1/bb"_s, .name = u"Cable"_s, .interface = u"eth0"_s, .subnets = {}, .cable = true, .router = u"bb"_s};
        const Network waiting{.id = {}, .name = u"Cable"_s, .interface = u"eth0"_s, .subnets = {}, .cable = true, .router = {}};
        const auto networks = [](const Sharing &sharing) {
            QStringList list;
            for (const QJsonValue &network : QJsonDocument::fromJson(sharing.status())[u"networks"_s].toArray()) {
                list << network[u"id"_s].toString() + (network[u"connected"_s].toBool() ? " connected"_L1 : ""_L1)
                        + (network[u"allowed"_s].toBool() ? " allowed"_L1 : ""_L1);
            }
            return list;
        };
        m_networks = {home};
        auto sharing = service();
        QCOMPARE(networks(*sharing), QStringList{u"1/aa connected"_s});
        QCOMPARE(sharing->share(m_people.first(), at(u"home/ana/Fotos"_s), u"Fotos"_s, {}), QString());
        QCOMPARE(networks(*sharing), QStringList{u"1/aa connected allowed"_s});

        m_networks = {hotel};
        sharing = service(); // it is remembered
        QCOMPARE(networks(*sharing), QStringList({u"1/bb connected"_s, u"1/aa allowed"_s}));
        QCOMPARE(sharing->allowNetwork(u"3"_s, true), u"Network"_s);
        QCOMPARE(sharing->allowNetwork(u"1/bb"_s, true), QString());
        QCOMPARE(sharing->allowNetwork(u"1/aa"_s, false), QString()); // without being there
        QCOMPARE(networks(*sharing), QStringList{u"1/bb connected allowed"_s});

        m_networks = {waiting};
        QCOMPARE(networks(*sharing), QStringList({u" connected"_s, u"1/bb allowed"_s}));
        QCOMPARE(sharing->allowNetwork({}, true), u"Router"_s);
        QCOMPARE(sharing->unshare(m_people.first(), at(u"home/ana/Fotos"_s)), QString());
        QCOMPARE(networks(*sharing), QStringList{u" connected"_s});
    }

    /** What somebody had opened already, for folders of their own, is not closed. */
    void openingsOfOthersAreKept()
    {
        if (m_bus.state() != QProcess::Running) {
            QSKIP("There is no dbus-daemon");
        }
        const Network home{.id = u"1"_s, .name = u"Casa"_s, .interface = u"wlan0"_s, .subnets = {u"192.168.1.0/24"_s}, .cable = false, .router = {}};
        const QStringList ours = Firewall::rules(home, true);
        QCOMPARE(ours.size(), 6);
        FakeFirewall fake;
        fake.open = {ours.first()};
        QThread thread;
        fake.moveToThread(&thread);
        thread.start();
        const auto stop = qScopeGuard([&thread] {
            QDBusConnection::disconnectFromBus(u"firewall"_s);
            thread.quit();
            thread.wait();
        });
        auto bus = QDBusConnection::connectToBus(qEnvironmentVariable("DBUS_SYSTEM_BUS_ADDRESS"), u"firewall"_s);
        QVERIFY(bus.registerObject(u"/org/fedoraproject/FirewallD1"_s, &fake, QDBusConnection::ExportScriptableSlots));
        QVERIFY(bus.registerService(u"org.fedoraproject.FirewallD1"_s));

        m_networks = {home};
        auto sharing = service();
        QCOMPARE(sharing->share(m_people.first(), at(u"home/ana/Fotos"_s), u"Fotos"_s, {}), QString());
        QCOMPARE(fake.open, ours);
        QCOMPARE(sharing->allowNetwork(u"1"_s, false), QString());
        QCOMPARE(fake.open, QStringList{ours.first()});
        QCOMPARE(sharing->allowNetwork(u"1"_s, true), QString());
        sharing = service(); // it remembers which ones are its own
        QVERIFY(sharing->apply());
        QCOMPARE(fake.open, ours);
        QCOMPARE(sharing->unshare(m_people.first(), at(u"home/ana/Fotos"_s)), QString());
        QCOMPARE(fake.open, QStringList{ours.first()});
    }

    /** The first folder is shared before the router answers. */
    void networkWithoutAnswerIsNotAllowed()
    {
        m_networks = {{.id = {}, .name = u"Cable"_s, .interface = u"eth0"_s, .subnets = {}, .cable = true, .router = {}}};
        const auto sharing = service();
        QCOMPARE(sharing->share(m_people.first(), at(u"home/ana/Fotos"_s), u"Fotos"_s, {}), QString());
        const QJsonValue network = QJsonDocument::fromJson(sharing->status())[u"networks"_s][0];
        QVERIFY(network[u"connected"_s].toBool());
        QVERIFY(!network[u"allowed"_s].toBool());
    }

    /** The real Samba understands what is written. */
    void configurationIsValid()
    {
        if (QStandardPaths::findExecutable(u"testparm"_s).isEmpty()) {
            QSKIP("Samba is not installed");
        }
        const auto sharing = service();
        QCOMPARE(sharing->share(m_people.first(), at(u"home/ana/Música"_s), u"Música (casa)"_s, {{u"luis"_s, u"write"_s}}), QString());
        const auto value = [this](const QString &name, const QString &section) {
            QProcess testparm;
            testparm.start(u"testparm"_s, {u"-s"_s, u"--section-name="_s + section, u"--parameter-name="_s + name, at(u"samba/smb.conf"_s)});
            testparm.waitForFinished();
            return QString::fromUtf8(testparm.readAllStandardOutput()).trimmed();
        };
        const QString name = u"Música (casa)"_s;
        QCOMPARE(value(u"path"_s, name), at(u"home/ana/Música"_s));
        QCOMPARE(value(u"force user"_s, name), u"ana"_s);
        QCOMPARE(value(u"valid users"_s, name), u"ana luis"_s);
        QCOMPARE(value(u"write list"_s, name), u"ana luis"_s);
        QCOMPARE(value(u"read only"_s, name), u"Yes"_s);
        QCOMPARE(value(u"available"_s, u"homes"_s), u"No"_s);
        QCOMPARE(value(u"workgroup"_s, u"global"_s), u"WORKGROUP"_s);
        QCOMPARE(value(u"server signing"_s, u"global"_s), u"required"_s);
    }

    void window()
    {
        const auto sharing = service();
        const QString fotos = at(u"home/ana/Fotos"_s);
        const auto info = [&](const QString &path) {
            return QJsonDocument::fromJson(sharing->info(m_people.first(), path)).object();
        };
        KLocalizedString::setApplicationDomain("plasmacenter_sharing");
        Folder::registerTypes();
        QQmlApplicationEngine engine;
        KLocalization::setupLocalizedContext(&engine);
        QSignalSpy warnings(&engine, &QQmlEngine::warnings);
        engine.loadFromModule("org.plasmacenter.sharing", "Main");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        auto *folder = engine.singletonInstance<Folder *>("org.plasmacenter.sharing", "Folder");
        QVERIFY(window && folder);
        // Without the answer of the service it would only have the header and the buttons, and KWin can leave it at that size.
        QVERIFY(!window->isVisible());
        QTRY_VERIFY(window->isVisible());
        QVERIFY2(window->height() >= 420, qPrintable(QString::number(window->height())));
        const auto item = [window](const QString &name) {
            const std::function<QQuickItem *(QQuickItem *)> find = [&](QQuickItem *parent) -> QQuickItem * {
                for (QQuickItem *child : parent->childItems()) {
                    if (child->objectName() == name) {
                        return child;
                    }
                    if (QQuickItem *found = find(child)) {
                        return found;
                    }
                }
                return nullptr;
            };
            return find(window->contentItem());
        };
        const auto picture = [window](const QString &name) {
            const QString shots = qEnvironmentVariable("SHARINGTEST_SHOTS");
            if (!shots.isEmpty()) {
                QCursor::setPos(0, 0);
                QTest::qWait(800);
                window->grabWindow().save(shots + u'/' + name + ".png"_L1);
            }
        };

        folder->setInfo(info(fotos));
        QTRY_COMPARE(window->height(), window->property("wanted").toInt());
        QVERIFY(!item(u"loading"_s)->isVisible());
        QCOMPARE(item(u"name"_s)->property("text").toString(), u"Fotos"_s);
        QVERIFY(item(u"accept"_s)->isEnabled());
        QVERIFY(!item(u"remove"_s)->isVisible());
        QVERIFY(!item(u"waiting"_s)->isVisible());
        auto *luis = item(u"access-luis"_s);
        QVERIFY(luis);
        luis->setProperty("currentIndex", 1);
        QMetaObject::invokeMethod(luis, "activated", Q_ARG(int, 1));
        QCOMPARE(window->property("chosen").value<QJSValue>().toVariant().toMap(), QVariantMap({{u"luis"_s, u"read"_s}}));
        QVERIFY(item(u"waiting"_s)->isVisible());
        picture(u"new"_s);
        item(u"name"_s)->setProperty("text", u"a/b"_s);
        QVERIFY(!item(u"accept"_s)->isEnabled());
        QVERIFY(item(u"nameProblem"_s)->isVisible());
        item(u"name"_s)->setProperty("text", u"Fotos"_s);

        QCOMPARE(sharing->share(m_people.first(), fotos, u"Fotos"_s, {{u"luis"_s, u"read"_s}}), QString());
        sharing->receive(0, u"ana"_s, "uno");
        QJsonObject shared = info(fotos);
        shared[u"computer"_s] = u"merlos"_s;
        shared[u"networks"_s] = QJsonArray{QJsonObject{{u"id"_s, u"1"_s}, {u"name"_s, u"Casa"_s}, {u"allowed"_s, true}}};
        folder->setInfo(shared);
        QVERIFY(!item(u"accept"_s)->isEnabled()); // nothing to save
        QVERIFY(item(u"remove"_s)->isVisible());
        QCOMPARE(folder->windowsAddress(), uR"(\\MERLOS\Fotos)"_s);
        QCOMPARE(folder->address(), u"smb://merlos.local/Fotos"_s);
        QTRY_VERIFY(item(u"network"_s));
        picture(u"shared"_s);

        folder->setInfo(info(at(u"home/ana/.ssh"_s)));
        QVERIFY(item(u"problem"_s)->isVisible());
        QVERIFY(!item(u"accept"_s)->isEnabled());
        picture(u"refused"_s);
        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.value(0).value(0).value<QList<QQmlError>>().value(0).toString()));
    }
};

QTEST_MAIN(SharingTest)

#include "sharingtest.moc"
