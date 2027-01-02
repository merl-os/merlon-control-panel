// The first boot assistant, used as a person would. With SETUPTEST_SHOTS=<folder> it also saves a picture of each page.
// The QML files are in the catalogue of the assistant, not in that of the app.
#undef TRANSLATION_DOMAIN
#define TRANSLATION_DOMAIN "merlos_setup"

#include "setup.h"
#include "backdrop.h"
#include "username.h"

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class SetupTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void theProgramShowsItsPages();
    void language();
    void withoutTheMouse();
    void theAccountHasToBeRight();
    void failureCanBeTriedAgain();
    void theWaitTellsWhatProtects();
    void theAssistantOfKdeIsOneClickAway();
    void shots();

private:
    void open(const QString &page = {});
    QQuickItem *item(const QString &name) const;
    void key(Qt::Key key, Qt::KeyboardModifiers modifiers = {});
    void write(const QString &text);
    void go(const QString &page);
    void shot(const QString &name);

    std::unique_ptr<QQmlApplicationEngine> m_engine;
    std::unique_ptr<Setup> m_setup;
    QQuickWindow *m_window = nullptr;
};

void SetupTest::initTestCase()
{
    KLocalizedString::setApplicationDomain("merlos_setup");
    if (QQuickStyle::name().isEmpty()) {
        QQuickStyle::setStyle(u"org.kde.desktop"_s); // outside Plasma
    }
}

void SetupTest::init()
{
    m_setup = std::make_unique<Setup>(nullptr);
}

void SetupTest::cleanup()
{
    m_engine.reset();
    m_window = nullptr;
    m_setup.reset();
}

void SetupTest::open(const QString &page)
{
    m_engine = std::make_unique<QQmlApplicationEngine>();
    m_engine->addImageProvider(u"backdrop"_s, new Backdrop);
    KLocalization::setupLocalizedContext(m_engine.get());
    m_engine->setInitialProperties({{u"windowed"_s, true}, {u"firstPage"_s, page}});
    m_engine->loadFromModule("org.merlos.setup", "Main");
    QVERIFY(!m_engine->rootObjects().isEmpty());
    m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
    QVERIFY(m_window);
    m_window->requestActivate();
    QVERIFY(QTest::qWaitForWindowExposed(m_window));
}

QQuickItem *SetupTest::item(const QString &name) const
{
    std::function<QQuickItem *(QQuickItem *)> find = [&](QQuickItem *from) -> QQuickItem * {
        if (from->objectName() == name && from->isVisible()) {
            return from;
        }
        const auto children = from->childItems();
        for (QQuickItem *child : children) {
            if (QQuickItem *found = find(child)) {
                return found;
            }
        }
        return nullptr;
    };
    return find(m_window->contentItem());
}

void SetupTest::key(Qt::Key key, Qt::KeyboardModifiers modifiers)
{
    QTest::keyClick(m_window, key, modifiers);
}

void SetupTest::write(const QString &text)
{
    // One by one, to whoever has the keyboard: as if they were pressed.
    for (const QChar letter : text) {
        QKeyEvent press(QEvent::KeyPress, 0, Qt::NoModifier, QString(letter));
        QCoreApplication::sendEvent(m_window, &press);
        QKeyEvent release(QEvent::KeyRelease, 0, Qt::NoModifier, QString(letter));
        QCoreApplication::sendEvent(m_window, &release);
    }
}

void SetupTest::go(const QString &page)
{
    const QVariantList pages = m_window->property("pages").toList();
    for (int i = 0; i < pages.size(); ++i) {
        if (pages[i].toMap()[u"name"_s] == page) {
            QMetaObject::invokeMethod(m_window, "go", Q_ARG(int, i));
        }
    }
}

void SetupTest::shot(const QString &name)
{
    QTest::qWait(900);
    m_window->grabWindow().save(qEnvironmentVariable("SETUPTEST_SHOTS") + u'/' + name + u".png"_s);
}

/** The others make the window themselves: this one is what the session opens. */
void SetupTest::theProgramShowsItsPages()
{
    QTemporaryDir home;
    QProcess program;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(u"HOME"_s, home.path());
    environment.insert(u"QT_FORCE_STDERR_LOGGING"_s, u"1"_s); // or they go to the journal
    program.setProcessEnvironment(environment);
    program.setProcessChannelMode(QProcess::MergedChannels);
    program.start(QStringLiteral(SETUP_PROGRAM), {u"--windowed"_s});
    QVERIFY(program.waitForStarted());
    // It has to stay open: it ends by itself if it has nothing to show.
    const bool ended = program.waitForFinished(4000);
    program.kill();
    program.waitForFinished();
    const QString said = QString::fromUtf8(program.readAll());
    QVERIFY2(!ended, qPrintable(said));
    QVERIFY2(!said.contains(u"org/merlos/setup/"_s), qPrintable(said));
}

void SetupTest::language()
{
    // What is on screen changes as soon as another one is chosen.
    open();
    QObject *page = item(u"language"_s)->property("item").value<QObject *>();
    for (const QString &language : {u"es"_s, u"en_US"_s, u"es"_s}) {
        m_setup->setLanguage(language);
        const bool spanish = language == u"es"_s;
        if (spanish && !KLocalizedString::isApplicationTranslatedInto(language)) {
            QSKIP("Without the translations installed");
        }
        QCOMPARE(page->property("title").toString().startsWith(u"¡Hola!"_s), spanish);
        QCOMPARE(m_setup->userNameProblem({}).startsWith(u"Escribe"_s), spanish);
    }
}

/** Everything with the keyboard, and what the helper is told in the end. */
void SetupTest::withoutTheMouse()
{
    QTemporaryDir folder;
    const QString told = folder.filePath(u"request.json"_s);
    m_setup->setHelper({u"/bin/sh"_s, u"-c"_s, u"cat >'%1'"_s.arg(told)});
    m_setup->setLanguage(u"en_US"_s);
    open();
    const auto now = [this] {
        const int index = m_window->property("index").toInt();
        return m_window->property("pages").toList()[index].toMap()[u"name"_s].toString();
    };
    const auto focused = [this] {
        // The name is that of the control, or of what it is in.
        for (QQuickItem *item = m_window->activeFocusItem(); item; item = item->parentItem()) {
            if (!item->objectName().isEmpty()) {
                return item->objectName();
            }
        }
        return QString();
    };
    QCOMPARE(now(), u"language"_s);
    if (std::ranges::any_of(m_setup->languages(), [](const QVariant &one) {
            return one.toMap()[u"id"_s] == u"es"_s;
        })) {
        write(u"espanol"_s); // without the accent
    } else {
        m_setup->setLanguage(u"es"_s); // the translations of Plasma are not installed here
    }
    key(Qt::Key_Return);
    QTRY_COMPARE(now(), u"region"_s);
    QCOMPARE(m_setup->language(), u"es"_s);
    QCOMPARE(m_setup->territory(), u"ES"_s);
    key(Qt::Key_Return);
    QTRY_COMPARE(now(), u"keyboard"_s);
    QCOMPARE(m_setup->keyboard(), u"es"_s);
    key(Qt::Key_Return);
    QTRY_COMPARE(now(), u"network"_s);
    m_window->setProperty("index", 4); // there is no network here
    QTRY_COMPARE(now(), u"computer"_s);
    key(Qt::Key_A, Qt::ControlModifier);
    write(u"torre"_s);
    key(Qt::Key_Return);

    QTRY_COMPARE(now(), u"account"_s);
    QTRY_COMPARE(focused(), u"fullName"_s);
    write(u"Álvaro Núñez"_s);
    key(Qt::Key_Tab);
    QCOMPARE(focused(), u"userName"_s);
    QCOMPARE(m_setup->property("userName").toString(), u"alvaro"_s);
    key(Qt::Key_Tab);
    QCOMPARE(focused(), u"password"_s);
    write(u"mirlo-1234"_s);
    // Straight to the other one, not to the button that shows it.
    key(Qt::Key_Tab);
    QCOMPARE(focused(), u"repeated"_s);
    key(Qt::Key_Backtab);
    QCOMPARE(focused(), u"password"_s);
    key(Qt::Key_Tab);
    write(u"mirlo-1234"_s);
    key(Qt::Key_Return);

    QTRY_COMPARE(now(), u"avatar"_s);
    const QList<QUrl> avatars = m_setup->avatars();
    if (avatars.size() > 1) {
        key(Qt::Key_Right);
        QCOMPARE(m_setup->property("avatar").toUrl(), avatars[1]);
    }
    key(Qt::Key_Return);
    QTRY_COMPARE(now(), u"look"_s);
    key(Qt::Key_Tab);
    key(Qt::Key_Space);
    QVERIFY(m_setup->dark());
    key(Qt::Key_Return);
    if (m_setup->protects()) {
        QTRY_COMPARE(now(), u"protection"_s);
        item(u"next"_s)->forceActiveFocus();
        key(Qt::Key_Return);
    }
    QTRY_COMPARE(m_setup->state(), u"done"_s);

    QFile file(told);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonObject request = QJsonDocument::fromJson(file.readAll()).object(), account = request[u"account"_s].toObject();
    QCOMPARE(account[u"name"_s], u"alvaro"_s);
    QCOMPARE(account[u"fullName"_s], u"Álvaro Núñez"_s);
    QCOMPARE(account[u"password"_s], u"mirlo-1234"_s);
    QCOMPARE(request[u"hostName"_s], u"torre"_s);
    QCOMPARE(request[u"timeZone"_s], u"Europe/Madrid"_s);
    QCOMPARE(request[u"keyboard"_s][u"layout"_s], u"es"_s);
    QVERIFY(request[u"locale"_s][0].toString().startsWith(u"LANG="_s)); // that of Spain, if it is installed here
    QCOMPARE(request[u"look"_s][u"dark"_s], true);
    // It is not kept once it is of no use.
    QVERIFY(m_setup->property("password").toString().isEmpty());
}

void SetupTest::theAccountHasToBeRight()
{
    open(u"account"_s);
    QQuickItem *next = item(u"next"_s);
    const auto fill = [this](const char *name, const char *user, const char *password, const char *repeated) {
        item(u"fullName"_s)->setProperty("text", QString::fromUtf8(name));
        item(u"userName"_s)->setProperty("text", QString::fromUtf8(user));
        item(u"password"_s)->setProperty("text", QString::fromUtf8(password));
        item(u"repeated"_s)->setProperty("text", QString::fromUtf8(repeated));
    };
    QVERIFY(!next->isEnabled());
    fill("Ana", "ana", "mirlo-1234", "mirlo-1234");
    QTRY_VERIFY(next->isEnabled());
    fill("Ana", "ana", "mirlo-1234", "mirlo-123");
    QTRY_VERIFY(!next->isEnabled());
    fill("Ana", "root", "mirlo-1234", "mirlo-1234");
    QTRY_VERIFY(!next->isEnabled());
    fill("Ana", "Ana", "mirlo-1234", "mirlo-1234");
    QTRY_VERIFY(!next->isEnabled());
    fill("Ana", "ana", "", "");
    QTRY_VERIFY(!next->isEnabled());
}

void SetupTest::failureCanBeTriedAgain()
{
    open(u"look"_s);
    m_setup->setProperty("password", u"mirlo-1234"_s);
    m_setup->setHelper({u"/bin/sh"_s, u"-c"_s, u"cat >/dev/null; echo '{\"step\":\"account\"}'; echo '{\"error\":\"useradd: full\"}'; exit 1"_s});
    m_setup->apply();
    QTRY_COMPARE(m_setup->state(), u"failed"_s);
    QCOMPARE(m_setup->error(), u"useradd: full"_s);
    m_setup->again();
    QCOMPARE(m_setup->state(), QString());
    QCOMPARE(m_setup->property("password").toString(), u"mirlo-1234"_s);
    // What is not essential does not spoil it.
    m_setup->setHelper({u"/bin/sh"_s, u"-c"_s, u"cat >/dev/null; echo '{\"skipped\":\"avatar\"}'"_s});
    m_setup->apply();
    QTRY_COMPARE(m_setup->state(), u"done"_s);
    QCOMPARE(m_setup->skipped(), QStringList{u"avatar"_s});
    QVERIFY(m_setup->error().isEmpty());
    // Nor does not finding the helper leave it waiting.
    m_setup->setHelper({u"/nonexistent"_s});
    m_setup->apply();
    QTRY_COMPARE(m_setup->state(), u"failed"_s);
}

void SetupTest::theWaitTellsWhatProtects()
{
    if (!m_setup->protects()) {
        QSKIP("Without Security");
    }
    // Only what was chosen is told, and it is not said to work until the helper says so.
    m_setup->setProperty("protection",
                         QVariantMap{{u"dns"_s, u"filtered"_s}, {u"vpn"_s, u"warp"_s}, {u"terms"_s, false}, {u"audit"_s, true}, {u"sensor"_s, true}});
    m_setup->setHelper(
        {u"/bin/sh"_s, u"-c"_s, u"cat >/dev/null; echo '{\"step\":\"protection\"}'; sleep 0.4; echo '{\"on\":\"dns\"}'; sleep 0.6; echo '{\"on\":\"audit\"}'"_s});
    open(u"look"_s);
    m_setup->apply();
    // Chosen rows are visible immediately (no fake delayed reveal), and DNS turns ready mid-run.
    QTRY_VERIFY(item(u"strength-dns"_s));
    QTRY_VERIFY(item(u"strength-sensor"_s));
    QVERIFY(!item(u"strength-dns"_s)->property("ready").toBool());
    QVERIFY(!item(u"start"_s));
    QTRY_VERIFY_WITH_TIMEOUT(item(u"strength-dns"_s)->property("ready").toBool(), 2000);
    // The end does not wait for anything extra.
    QTRY_COMPARE_WITH_TIMEOUT(m_setup->state(), u"done"_s, 3000);
    QTRY_VERIFY(item(u"start"_s));
    QTRY_VERIFY(item(u"strength-sensor"_s));
    for (const QString &name : m_setup->builtIn()) {
        QVERIFY(item(u"strength-"_s + name)->property("ready").toBool());
    }
    QVERIFY(item(u"strength-dns"_s)->property("ready").toBool());
    QVERIFY(!item(u"strength-sensor"_s)->property("ready").toBool()); // half of it is missing
    QVERIFY(!item(u"strength-firewall"_s));
    QVERIFY(!item(u"strength-vpn"_s)); // its terms were not accepted
}

/** What the session opens: that of KDE unless ours ends well. */
void SetupTest::theAssistantOfKdeIsOneClickAway()
{
    QFile file(QStringLiteral(SETUP_SESSION));
    QVERIFY(file.open(QIODevice::ReadOnly));
    QTemporaryDir folder;
    const QString script =
        QString::fromUtf8(file.readAll()).replace(u"/usr/libexec"_s, folder.path()).replace(u"getent passwd"_s, u"cat '%1/passwd'"_s.arg(folder.path()));
    const auto save = [&folder](const QString &name, const QString &text) {
        QFile out(folder.filePath(name));
        return out.open(QIODevice::WriteOnly) && out.write(text.toUtf8()) >= 0 && out.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    };
    const auto opens = [&script] {
        QProcess shell;
        shell.start(u"/bin/sh"_s, {u"-c"_s, script});
        shell.waitForFinished();
        return QString::fromUtf8(shell.readAllStandardOutput()).simplified();
    };
    QVERIFY(save(u"passwd"_s, u"root:x:0:0::/root:/bin/sh\nnobody:x:65534:65534::/:/bin/false\n"_s));
    QVERIFY(save(u"plasma-setup"_s, u"#!/bin/sh\necho kde\n"_s));
    QCOMPARE(opens(), u"kde"_s); // ours is not installed
    QVERIFY(save(u"merlos-setup"_s, u"#!/bin/sh\necho ours\n"_s));
    QCOMPARE(opens(), u"ours"_s);
    for (const QString &end : {u"exit 2"_s, u"exit 3"_s, u"kill -SEGV $$"_s}) {
        QVERIFY(save(u"merlos-setup"_s, u"#!/bin/sh\necho ours\n"_s + end + u'\n'));
        QCOMPARE(opens(), u"ours kde"_s);
    }
    // The installer has already made an account.
    QVERIFY(save(u"passwd"_s, u"ana:x:1000:1000::/home/ana:/bin/bash\n"_s));
    QCOMPARE(opens(), u"kde"_s);
}

void SetupTest::shots()
{
    if (qEnvironmentVariableIsEmpty("SETUPTEST_SHOTS")) {
        QSKIP("SETUPTEST_SHOTS is not set");
    }
    m_setup->setLanguage(u"es"_s);
    open();
    m_window->resize(qEnvironmentVariable("SETUPTEST_WIDTH", u"1366"_s).toInt(), qEnvironmentVariable("SETUPTEST_HEIGHT", u"768"_s).toInt());
    shot(u"01-idioma"_s);
    go(u"region"_s);
    shot(u"02-region"_s);
    go(u"keyboard"_s);
    shot(u"03-teclado"_s);
    go(u"network"_s);
    item(u"network"_s)->property("item").value<QObject *>()->setProperty("source", QUrl::fromLocalFile(QStringLiteral(FAKE_NETWORKS)));
    shot(u"04-red"_s);
    go(u"computer"_s);
    shot(u"05-equipo"_s);
    go(u"account"_s);
    write(u"Alberto"_s);
    key(Qt::Key_Tab);
    key(Qt::Key_Tab);
    write(u"mirlo-1234"_s);
    key(Qt::Key_Tab);
    write(u"mirlo-1234"_s);
    shot(u"06-cuenta"_s);
    go(u"avatar"_s);
    shot(u"07-avatar"_s);
    go(u"look"_s);
    shot(u"08-aspecto"_s);
    go(u"protection"_s);
    shot(u"09-proteccion"_s);
    m_setup->setHelper({u"/bin/sh"_s,
                        u"-c"_s,
                        u"cat >/dev/null; echo '{\"step\":\"account\"}'; sleep 5; echo '{\"step\":\"protection\"}'; sleep 33;"
                        "for part in dns audit sensor firewall; do echo '{\"on\":\"'$part'\"}'; done"_s});
    m_setup->apply();
    shot(u"10-preparando"_s);
    QTest::qWait(9500);
    shot(u"11-preparando"_s);
    QTest::qWait(19000);
    shot(u"12-preparando"_s);
    QTRY_COMPARE_WITH_TIMEOUT(m_setup->state(), u"done"_s, 15000);
    shot(u"13-listo"_s);
    // Without internet.
    m_setup->setHelper(
        {u"/bin/sh"_s, u"-c"_s, u"cat >/dev/null; for part in audit firewall; do echo '{\"on\":\"'$part'\"}'; done; echo '{\"skipped\":\"protection\"}'"_s});
    m_setup->apply();
    QTest::qWait(2000);
    shot(u"14-sin-internet"_s);
}

QTEST_MAIN(SetupTest)
#include "setuptest.moc"
