// What the first boot assistant does as administrator, in a pretended computer.
#include "steps.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class SetupHelperTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();

    void everything();
    void whatIsNotRight_data();
    void whatIsNotRight();
    void onlyOnce();
    void withoutAnAccountNothingIsLeft_data();
    void withoutAnAccountNothingIsLeft();
    void theRestCanFail();
    void whatWorksIsTold();
    void withoutProtections();

private:
    QString path(const QString &name) const
    {
        return m_root->path() + name;
    }
    void put(const QString &name)
    {
        QDir().mkpath(QFileInfo(path(name)).path());
        QFile file(path(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    /** The whole line of the first command that has all of that. */
    QString command(const QString &words) const;

    std::unique_ptr<QTemporaryDir> m_root;
    Steps::Host m_host;
    QJsonObject m_request;
    QStringList m_commands;
    QStringList m_failing; // the commands that have one of these
    QByteArray m_results; // what aegisctl answers
    QList<QJsonObject> m_said;
    QByteArray m_password;
    bool m_exists = false, m_authorized = false;
};

void SetupHelperTest::init()
{
    m_root = std::make_unique<QTemporaryDir>();
    m_commands.clear();
    m_failing.clear();
    m_results.clear();
    m_said.clear();
    m_password.clear();
    m_exists = m_authorized = false;
    put(u"/usr/share/zoneinfo/Europe/Madrid"_s);
    put(u"/usr/share/plasma/avatars/MerlOS/Fox.png"_s);
    put(u"/usr/share/wallpapers/MerlonArcos/metadata.json"_s);
    put(u"/etc/plasmalogin.conf.d/99-plasma-setup.conf"_s);
    put(u"/etc/shadow"_s);

    m_host.root = m_root->path();
    m_host.run = [this](const QStringList &command, const QByteArray &input, int) -> Steps::Ran {
        const QString line = command.join(u' ');
        m_commands << line;
        for (const QString &failing : std::as_const(m_failing)) {
            if (line.contains(failing)) {
                return {1, {}, u"no"_s};
            }
        }
        if (command.first() == u"useradd") {
            m_exists = true;
        } else if (command.first() == u"userdel") {
            m_exists = false;
        } else if (command.first() == u"chpasswd") {
            m_password = input;
        } else if (line.contains(u"kreadconfig6"_s)) {
            return {0, line.contains(u"Dark"_s) ? "org.aerro.dark\n" : "org.aerro.light\n", {}};
        } else if (line.contains(u"aegisctl"_s)) {
            m_authorized = QFile::exists(path(u"/etc/polkit-1/rules.d/00-merlos-setup-protection.rules"_s));
            return {m_results.contains("no internet") ? 1 : 0, m_results, {}};
        }
        return {0, {}, {}};
    };
    m_host.person = [this](const QString &) {
        return m_exists ? std::optional(Steps::Person{1000, u"/var/home/ana"_s}) : std::nullopt;
    };
    m_host.hasPeople = [this] {
        return m_exists;
    };
    m_host.say = [this](const QJsonObject &what) {
        m_said << what;
    };
    m_request = {
        {u"locale"_s, QJsonArray{u"LANG=es_ES.UTF-8"_s}},
        {u"keyboard"_s, QJsonObject{{u"layout"_s, u"es"_s}, {u"variant"_s, u"cat"_s}}},
        {u"timeZone"_s, u"Europe/Madrid"_s},
        {u"hostName"_s, u"torre"_s},
        {u"account"_s,
         QJsonObject{
             {u"name"_s, u"ana"_s},
             {u"fullName"_s, u"Ana Núñez"_s},
             {u"password"_s, u"a:b c"_s},
             {u"avatar"_s, u"/usr/share/plasma/avatars/MerlOS/Fox.png"_s},
         }},
        {u"look"_s, QJsonObject{{u"dark"_s, true}, {u"accent"_s, u"#0f9d8a"_s}, {u"wallpaper"_s, u"MerlonArcos"_s}}},
        {u"protection"_s,
         QJsonObject{{u"dns"_s, u"filtered"_s}, {u"vpn"_s, u""_s}, {u"terms"_s, false}, {u"firewall"_s, true}, {u"audit"_s, true}, {u"sensor"_s, true}}},
    };
}

QString SetupHelperTest::command(const QString &words) const
{
    for (const QString &line : m_commands) {
        if (line.contains(words)) {
            return line;
        }
    }
    return {};
}

void SetupHelperTest::everything()
{
    QCOMPARE(Steps::run(m_request, m_host), 0);
    QCOMPARE(command(u"useradd"_s), u"useradd -m -U -G wheel -c Ana Núñez ana"_s);
    QCOMPARE(m_password, "ana:a:b c\n");
    QVERIFY(QFile::exists(path(u"/etc/plasma-setup-done"_s)));
    QVERIFY(!QFile::exists(path(u"/etc/plasmalogin.conf.d/99-plasma-setup.conf"_s)));
    QVERIFY(m_commands.contains(u"localectl set-locale LANG=es_ES.UTF-8"_s));
    QVERIFY(m_commands.contains(u"localectl set-x11-keymap es pc105 cat"_s));
    QVERIFY(m_commands.contains(u"timedatectl set-timezone Europe/Madrid"_s));
    QVERIFY(m_commands.contains(u"hostnamectl set-hostname torre"_s));
    QVERIFY(command(u"SetIconFile"_s).contains(u"/User1000 "_s));
    QVERIFY(command(u"LookAndFeelPackage"_s).endsWith(u"org.aerro.dark"_s));
    // What is of the account is never done as administrator.
    for (const QString &line : std::as_const(m_commands)) {
        if (line.contains(u"config6"_s) || line.contains(u"aegisctl"_s) || line.contains(u"/var/home/ana/"_s)) {
            QVERIFY2(line.startsWith(u"runuser -u ana -- env -i "_s), qPrintable(line));
        }
        QVERIFY2(!line.contains(u"a:b c"_s), "The password can be seen in the list of processes");
    }
    QVERIFY(command(u"aegisctl setup"_s).endsWith(u"aegisctl setup --finish --pkexec --stream --dns filtered --firewall on --audit --tetragon"_s));
    QVERIFY(m_authorized);
    QVERIFY(!QFile::exists(path(u"/etc/polkit-1/rules.d/00-merlos-setup-protection.rules"_s)));

    QStringList steps;
    for (const QJsonObject &one : std::as_const(m_said)) {
        QVERIFY(one.contains(u"step"_s));
        steps << one[u"step"_s].toString();
    }
    QCOMPARE(steps, (QStringList{u"account"_s, u"system"_s, u"look"_s, u"protection"_s}));
}

void SetupHelperTest::whatIsNotRight_data()
{
    QTest::addColumn<QStringList>("where");
    QTest::addColumn<QJsonValue>("value");
    const auto row = [](const char *name, const QStringList &where, const QJsonValue &value) {
        QTest::newRow(name) << where << value;
    };
    row("the administrator", {u"account"_s, u"name"_s}, u"root"_s);
    row("an option", {u"account"_s, u"name"_s}, u"-o"_s);
    row("another line of passwd", {u"account"_s, u"fullName"_s}, u"Ana:/:/bin/sh"_s);
    row("without a password", {u"account"_s, u"password"_s}, u""_s);
    row("the password of another", {u"account"_s, u"password"_s}, u"a\nroot:b"_s);
    row("a picture of the administrator", {u"account"_s, u"avatar"_s}, u"/etc/shadow"_s);
    row("a picture out of its folder", {u"account"_s, u"avatar"_s}, u"/usr/share/plasma/avatars/../../../../etc/shadow"_s);
    row("a file as a time zone", {u"timeZone"_s}, u"../../../etc/shadow"_s);
    row("an unknown time zone", {u"timeZone"_s}, u"Europe/Atlantis"_s);
    row("a name with spaces", {u"hostName"_s}, u"my computer"_s);
    row("another variable", {u"locale"_s}, QJsonArray{u"LD_PRELOAD=x"_s});
    row("no language", {u"locale"_s}, QJsonArray());
    row("a keyboard with options", {u"keyboard"_s, u"layout"_s}, u"--help"_s);
    row("an accent with a command", {u"look"_s, u"accent"_s}, u"#0f9d8a\nExec=x"_s);
    row("a wallpaper from elsewhere", {u"look"_s, u"wallpaper"_s}, u".."_s);
    row("an unknown DNS", {u"protection"_s, u"dns"_s}, u"--tetragon"_s);
}

void SetupHelperTest::whatIsNotRight()
{
    QFETCH(const QStringList, where);
    QFETCH(const QJsonValue, value);
    if (where.size() == 1) {
        m_request[where[0]] = value;
    } else {
        QJsonObject part = m_request[where[0]].toObject();
        part[where[1]] = value;
        m_request[where[0]] = part;
    }
    QCOMPARE(Steps::run(m_request, m_host), 1);
    QVERIFY(m_commands.isEmpty());
    QVERIFY(!QFile::exists(path(u"/etc/plasma-setup-done"_s)));
    QVERIFY(m_said.last().contains(u"error"_s));
}

void SetupHelperTest::onlyOnce()
{
    QCOMPARE(Steps::run(m_request, m_host), 0);
    m_commands.clear();
    QCOMPARE(Steps::run(m_request, m_host), 1);
    m_exists = false;
    QCOMPARE(Steps::run(m_request, m_host), 1);
    QVERIFY(QFile::remove(path(u"/etc/plasma-setup-done"_s)));
    m_exists = true;
    QCOMPARE(Steps::run(m_request, m_host), 1);
    QVERIFY(m_commands.isEmpty());
}

void SetupHelperTest::withoutAnAccountNothingIsLeft_data()
{
    QTest::addColumn<QString>("failing");
    QTest::newRow("useradd") << u"useradd"_s;
    QTest::newRow("chpasswd") << u"chpasswd"_s;
}

void SetupHelperTest::withoutAnAccountNothingIsLeft()
{
    QFETCH(const QString, failing);
    m_failing << failing;
    QCOMPARE(Steps::run(m_request, m_host), 1);
    QVERIFY(m_commands.contains(u"userdel -r ana"_s));
    // The assistant opens again with the computer.
    QVERIFY(!QFile::exists(path(u"/etc/plasma-setup-done"_s)));
    QVERIFY(QFile::exists(path(u"/etc/plasmalogin.conf.d/99-plasma-setup.conf"_s)));
    QCOMPARE(m_said.last()[u"error"_s].toString(), QString(failing + u": no"_s));
    // And once what was wrong is solved, it works.
    m_failing.clear();
    QCOMPARE(Steps::run(m_request, m_host), 0);
}

void SetupHelperTest::theRestCanFail()
{
    m_failing << u"localectl"_s << u"busctl"_s << u"kwriteconfig6"_s << u"aegisctl"_s;
    QCOMPARE(Steps::run(m_request, m_host), 0);
    QStringList skipped;
    for (const QJsonObject &one : std::as_const(m_said)) {
        if (one.contains(u"skipped"_s)) {
            skipped << one[u"skipped"_s].toString();
        }
    }
    QCOMPARE(skipped, (QStringList{u"system"_s, u"avatar"_s, u"look"_s, u"protection"_s}));
    QVERIFY(m_commands.contains(u"timedatectl set-timezone Europe/Madrid"_s));
    QVERIFY(QFile::exists(path(u"/etc/plasma-setup-done"_s)));
    QVERIFY(!QFile::exists(path(u"/etc/polkit-1/rules.d/00-merlos-setup-protection.rules"_s)));
}

void SetupHelperTest::whatWorksIsTold()
{
    // As aegisctl --stream writes it (one JSON line per finished protection): one that fails does not stop the others.
    m_results = "{\"part\": \"dns\", \"error\": null}\n{\"part\": \"audit\", \"error\": null}\n{\"part\": \"sensor\", \"error\": \"no internet\"}\n"
                "{\"part\": \"firewall\", \"error\": null}\n";
    const auto told = [this](const QString &what) {
        QStringList all;
        for (const QJsonObject &one : std::as_const(m_said)) {
            if (one.contains(what)) {
                all << one[what].toString();
            }
        }
        return all;
    };
    QCOMPARE(Steps::run(m_request, m_host), 0);
    QCOMPARE(told(u"on"_s), (QStringList{u"dns"_s, u"audit"_s, u"firewall"_s}));
    QCOMPARE(told(u"skipped"_s), QStringList{u"protection"_s});
    // Legacy JSON array output still works too.
    init();
    m_results = R"([{"part": "dns", "error": null}, {"part": "firewall", "error": null}])";
    QCOMPARE(Steps::run(m_request, m_host), 0);
    QCOMPARE(told(u"on"_s), (QStringList{u"dns"_s, u"firewall"_s}));
    // Turning the firewall off went well too, but it does not protect anything.
    init();
    m_results = "{\"part\": \"firewall\", \"error\": null}\n";
    m_request[u"protection"_s] = QJsonObject{{u"firewall"_s, false}};
    QCOMPARE(Steps::run(m_request, m_host), 0);
    QVERIFY(told(u"on"_s).isEmpty());
}

void SetupHelperTest::withoutProtections()
{
    // None is a choice, and it has to be remembered; not having Security is not.
    m_request[u"protection"_s] =
        QJsonObject{{u"dns"_s, u""_s}, {u"vpn"_s, u"warp"_s}, {u"terms"_s, false}, {u"firewall"_s, false}, {u"audit"_s, false}, {u"sensor"_s, false}};
    QCOMPARE(Steps::run(m_request, m_host), 0);
    QVERIFY(command(u"aegisctl setup"_s).endsWith(u"aegisctl setup --finish --pkexec --stream --firewall off"_s));
    // Without OpenSnitch there is nothing to turn off.
    init();
    m_request[u"protection"_s] = QJsonObject{{u"dns"_s, u"encrypted"_s}, {u"vpn"_s, u"warp"_s}, {u"terms"_s, true}, {u"firewall"_s, QJsonValue()}};
    QCOMPARE(Steps::run(m_request, m_host), 0);
    QVERIFY(command(u"aegisctl setup"_s).endsWith(u"aegisctl setup --finish --pkexec --stream --dns encrypted --warp --accept-warp-terms"_s));
    init();
    m_request[u"protection"_s] = QJsonValue();
    QCOMPARE(Steps::run(m_request, m_host), 0);
    QVERIFY(command(u"aegisctl"_s).isEmpty());
}

QTEST_GUILESS_MAIN(SetupHelperTest)
#include "setuphelpertest.moc"
