#include "taskbar.h"

#include <QJSEngine>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

/** Only pretends to be Plasma: it runs the scripts, but on panels that are not on any screen. */
class FakePlasma : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.PlasmaShell")
public:
    FakePlasma()
    {
        js(uR"(
            var bars = [], opened = "", printed = "";
            function print(text) { printed += text; }
            function panels() { return bars; }
            function widget(type, config) {
                return {
                    type, config, saved: 0,
                    readConfig(key, fallback) { return key in this.config ? this.config[key] : fallback; },
                    writeConfig(key, value) { this.config[key] = value; },
                    reloadConfig() { this.saved += 1; },
                    showConfigurationInterface() { opened = this.type; }
                };
            }
            function bar(height, items) {
                return { height, widgets(type) { return type ? items.filter(w => w.type === type) : items; } };
            }
        )"_s);
    }

    QJSValue js(const QString &code)
    {
        const QJSValue value = m_engine.evaluate(code);
        if (value.isError()) {
            qWarning() << "In the script:" << value.toString();
        }
        return value;
    }

public Q_SLOTS:
    Q_SCRIPTABLE QString evaluateScript(const QString &script)
    {
        js(u"printed = '';"_s);
        js(script);
        return js(u"printed"_s).toString();
    }

private:
    QJSEngine m_engine;
};

/** On a bus of its own: the taskbar of who runs it is never touched. */
class TaskbarTest : public QObject
{
    Q_OBJECT

    QProcess m_daemon;
    QString m_address;
    std::unique_ptr<FakePlasma> m_plasma;
    std::unique_ptr<Taskbar> m_taskbar;

    QDBusConnection service()
    {
        return QDBusConnection::connectToBus(m_address, u"service"_s);
    }
    void answered(const std::function<void()> &action)
    {
        QSignalSpy spy(m_taskbar.get(), &Taskbar::changed);
        action();
        QVERIFY(spy.wait());
    }
    QVariant js(const QString &code)
    {
        return m_plasma->js(code).toVariant();
    }

private Q_SLOTS:
    void initTestCase()
    {
        const QString program = QStandardPaths::findExecutable(u"dbus-daemon"_s);
        if (program.isEmpty()) {
            QSKIP("There is no dbus-daemon");
        }
        m_daemon.start(program, {u"--session"_s, u"--nofork"_s, u"--print-address"_s});
        QVERIFY(m_daemon.waitForReadyRead());
        m_address = QString::fromUtf8(m_daemon.readLine().trimmed());
        QVERIFY(service().isConnected());
    }

    void init()
    {
        m_plasma = std::make_unique<FakePlasma>();
        QVERIFY(service().registerObject(u"/PlasmaShell"_s, m_plasma.get(), QDBusConnection::ExportScriptableSlots));
        QVERIFY(service().registerService(u"org.kde.plasmashell"_s));
        m_taskbar = std::make_unique<Taskbar>(QDBusConnection::connectToBus(m_address, u"client"_s));
        // The one of the distribution, and a panel of the user that is none of our business.
        js(uR"(
            var tasks = widget("org.kde.plasma.icontasks", { iconSpacing: 1 });
            var tray = widget("org.plasmacenter.tray", {});
            var quick = widget("org.plasmacenter.quicksettings", {});
            var clock = widget("org.kde.plasma.digitalclock", {});
            var other = bar(30, [clock]);
            bars = [other, bar(52, [tasks, tray, quick])];
        )"_s);
    }

    void cleanup()
    {
        m_taskbar.reset();
        service().unregisterService(u"org.kde.plasmashell"_s);
        service().unregisterObject(u"/PlasmaShell"_s);
        m_plasma.reset();
    }

    void cleanupTestCase()
    {
        QDBusConnection::disconnectFromBus(u"client"_s);
        QDBusConnection::disconnectFromBus(u"service"_s);
        m_daemon.kill();
        m_daemon.waitForFinished();
    }

    void reads()
    {
        QVERIFY(!m_taskbar->isAvailable());
        answered([this] { m_taskbar->refresh(); });
        QVERIFY(m_taskbar->isAvailable());
        QVERIFY(m_taskbar->hasTray());
        QVERIFY(m_taskbar->hasOwnIcons());
        QCOMPARE(m_taskbar->size(), Taskbar::Medium);
        QCOMPARE(m_taskbar->spacing(), 1);
        QCOMPARE(m_taskbar->systemIconSize(), 20);
        QVERIFY(!m_taskbar->showsAll());
        QVERIFY(m_taskbar->isDefault());
        // Asking does not write.
        QCOMPARE(js(u"tasks.saved + tray.saved + quick.saved"_s).toInt(), 0);
    }

    void size_data()
    {
        QTest::addColumn<int>("height");
        QTest::addColumn<Taskbar::Size>("size");
        QTest::newRow("small") << 38 << Taskbar::Small;
        QTest::newRow("as it was before") << 48 << Taskbar::Medium;
        QTest::newRow("medium") << 52 << Taskbar::Medium;
        QTest::newRow("where Plasma changes to icons of 48") << 56 << Taskbar::Large;
        QTest::newRow("large") << 68 << Taskbar::Large;
    }
    void size()
    {
        QFETCH(int, height);
        QFETCH(Taskbar::Size, size);
        js(u"bars[1].height = %1"_s.arg(height));
        answered([this] { m_taskbar->refresh(); });
        QCOMPARE(m_taskbar->size(), size);
        QCOMPARE(m_taskbar->isDefault(), height == 52);
    }

    void changes()
    {
        answered([this] { m_taskbar->setSize(Taskbar::Large); });
        QCOMPARE(js(u"bars[1].height"_s).toInt(), 68);
        QCOMPARE(m_taskbar->size(), Taskbar::Large);
        QCOMPARE(js(u"other.height"_s).toInt(), 30);

        answered([this] { m_taskbar->setSpacing(3); });
        QCOMPARE(js(u"tasks.config.iconSpacing"_s).toInt(), 3);
        QCOMPARE(m_taskbar->spacing(), 3);

        answered([this] { m_taskbar->setSystemIconSize(24); });
        QCOMPARE(js(u"tray.config.iconSize"_s).toInt(), 24);
        QCOMPARE(js(u"quick.config.iconSize"_s).toInt(), 24);
        QCOMPARE(js(u"'iconSize' in clock.config"_s).toBool(), false);

        answered([this] { m_taskbar->setShowsAll(true); });
        QCOMPARE(js(u"tray.config.showAllItems"_s).toBool(), true);
        QVERIFY(m_taskbar->showsAll());
        QVERIFY(!m_taskbar->isDefault());

        answered([this] { m_taskbar->reset(); });
        QVERIFY(m_taskbar->isDefault());
        QCOMPARE(js(u"bars[1].height"_s).toInt(), 52);
        QCOMPARE(js(u"tray.config.showAllItems"_s).toBool(), false);
    }

    void choosing()
    {
        answered([this] { m_taskbar->chooseIcons(); });
        QCOMPARE(js(u"opened"_s).toString(), u"org.plasmacenter.tray"_s);
    }

    void trayOfPlasma()
    {
        js(uR"(bars = [bar(52, [tasks, widget("org.kde.plasma.systemtray", { showAllItems: true })])])"_s);
        answered([this] { m_taskbar->refresh(); });
        QVERIFY(m_taskbar->hasTray());
        QVERIFY(m_taskbar->showsAll());
        QVERIFY(!m_taskbar->hasOwnIcons());
    }

    void nothingToChange()
    {
        js(u"bars = [other]"_s);
        answered([this] { m_taskbar->setSize(Taskbar::Small); });
        QVERIFY(!m_taskbar->isAvailable());
        QCOMPARE(js(u"other.height"_s).toInt(), 30);

        service().unregisterService(u"org.kde.plasmashell"_s);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"^Plasma did not answer"_s));
        answered([this] { m_taskbar->refresh(); });
        QVERIFY(!m_taskbar->isAvailable());
    }
};

QTEST_GUILESS_MAIN(TaskbarTest)
#include "taskbartest.moc"
