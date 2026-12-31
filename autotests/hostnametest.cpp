#include "hostname.h"
#include "modulecatalog.h"
#include "navigator.h"

#include <KLocalizedQmlContext>
#include <QDBusContext>
#include <QDBusMessage>
#include <QProcess>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>
#include <qqml.h>

using namespace Qt::StringLiterals;

/** Only pretends to be systemd-hostnamed. */
class FakeHostnamed : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.hostname1")
    Q_PROPERTY(QString StaticHostname MEMBER name)
public:
    using QObject::QObject;

    QString name = u"old"_s;
    QStringList calls;
    QString failure; ///< name of the D-Bus error to answer with
    bool silent = false; ///< as while the user types the password
    QDBusMessage pending;

    void announce(QDBusConnection bus)
    {
        auto signal = QDBusMessage::createSignal(u"/org/freedesktop/hostname1"_s, u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s);
        signal << u"org.freedesktop.hostname1"_s << QVariantMap{{u"Hostname"_s, name}} << QStringList();
        bus.send(signal);
    }

public Q_SLOTS:
    Q_SCRIPTABLE void SetStaticHostname(const QString &value, bool interactive)
    {
        calls << u"static %1 %2 %3"_s.arg(value).arg(interactive).arg(message().isInteractiveAuthorizationAllowed());
        if (!failure.isEmpty()) {
            sendErrorReply(failure, u"No luck"_s);
        } else if (silent) {
            setDelayedReply(true);
            pending = message();
        } else {
            name = value;
        }
    }
    Q_SCRIPTABLE void SetPrettyHostname(const QString &value, bool interactive)
    {
        calls << u"pretty %1 %2"_s.arg(value).arg(interactive);
    }
};

/** On a bus of its own: the name of the computer that runs it is never touched. */
class HostNameTest : public QObject
{
    Q_OBJECT

    QProcess m_daemon;
    QString m_address;
    std::unique_ptr<FakeHostnamed> m_fake;

    /** Among what is seen: what a dialog puts in PageDialog belongs to the dialog. */
    static QQuickItem *find(QQuickItem *item, const QString &name)
    {
        if (item->objectName() == name) {
            return item;
        }
        for (QQuickItem *child : item->childItems()) {
            if (QQuickItem *found = find(child, name)) {
                return found;
            }
        }
        return nullptr;
    }

    QDBusConnection service()
    {
        return QDBusConnection::connectToBus(m_address, u"service"_s);
    }
    QDBusConnection client()
    {
        return QDBusConnection::connectToBus(m_address, u"client"_s);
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
        QVERIFY(client().isConnected());
    }

    void init()
    {
        m_fake = std::make_unique<FakeHostnamed>();
        QVERIFY(service().registerObject(u"/org/freedesktop/hostname1"_s,
                                         m_fake.get(),
                                         QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportAllProperties));
        QVERIFY(service().registerService(u"org.freedesktop.hostname1"_s));
    }

    void cleanup()
    {
        service().unregisterService(u"org.freedesktop.hostname1"_s);
        service().unregisterObject(u"/org/freedesktop/hostname1"_s);
        m_fake.reset();
    }

    void cleanupTestCase()
    {
        QDBusConnection::disconnectFromBus(u"client"_s);
        QDBusConnection::disconnectFromBus(u"service"_s);
        m_daemon.kill();
        m_daemon.waitForFinished();
    }

    void validNames_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("valid");
        QTest::newRow("simple") << u"ryzen"_s << true;
        QTest::newRow("mixed") << u"PC-de-Ana-2"_s << true;
        QTest::newRow("one letter") << u"a"_s << true;
        QTest::newRow("starts with a number") << u"3com"_s << true;
        QTest::newRow("domain") << u"pc.example.org"_s << true;
        QTest::newRow("longest label") << QString(63, u'a') << true;
        QTest::newRow("label too long") << QString(64, u'a') << false;
        QTest::newRow("longest") << QString(QString(32, u'a') + u'.' + QString(31, u'a')) << true;
        QTest::newRow("too long") << QString(QString(32, u'a') + u'.' + QString(32, u'a')) << false;
        QTest::newRow("empty") << QString() << false;
        QTest::newRow("space") << u"my pc"_s << false;
        QTest::newRow("end of line") << u"pc\n"_s << false;
        QTest::newRow("accent") << u"salón"_s << false;
        QTest::newRow("underscore") << u"my_pc"_s << false;
        QTest::newRow("hyphen first") << u"-pc"_s << false;
        QTest::newRow("hyphen last") << u"pc-"_s << false;
        QTest::newRow("empty label") << u"pc..org"_s << false;
        QTest::newRow("dot last") << u"pc."_s << false;
        QTest::newRow("only numbers") << u"1234"_s << false;
        QTest::newRow("address") << u"10.0.0.1"_s << false;
    }
    void validNames()
    {
        QFETCH(QString, name);
        QTEST(HostName::isValid(name), "valid");
    }

    void renames()
    {
        HostName host(client());
        QTRY_VERIFY(host.canRename());
        QSignalSpy finished(&host, &HostName::finished);
        QSignalSpy named(&host, &HostName::nameChanged);
        host.rename(u"new"_s);
        QVERIFY(host.isBusy());
        QVERIFY(finished.wait());
        QCOMPARE(finished.first().first().toString(), QString());
        QVERIFY(!host.isBusy());
        QCOMPARE(host.name(), u"new"_s);
        QCOMPARE(named.count(), 1);
        // The other name goes second, once there is permission.
        QTRY_COMPARE(m_fake->calls, QStringList({u"static new 1 1"_s, u"pretty  1"_s}));
    }

    void saysWhyItFailed_data()
    {
        QTest::addColumn<QString>("failure");
        QTest::addColumn<QString>("text");
        QTest::newRow("denied") << u"org.freedesktop.DBus.Error.AccessDenied"_s << u"authorize"_s;
        QTest::newRow("cancelled") << u"org.freedesktop.DBus.Error.InteractiveAuthorizationRequired"_s << u"authorize"_s;
        QTest::newRow("other") << u"org.freedesktop.DBus.Error.FileNotFound"_s << u"No luck"_s;
    }
    void saysWhyItFailed()
    {
        QFETCH(QString, failure);
        QFETCH(QString, text);
        HostName host(client());
        const QString before = host.name();
        m_fake->failure = failure;
        QSignalSpy finished(&host, &HostName::finished);
        host.rename(u"new"_s);
        QVERIFY(finished.wait());
        QVERIFY2(finished.first().first().toString().contains(text), qPrintable(finished.first().first().toString()));
        QCOMPARE(host.name(), before);
        QVERIFY(!host.isBusy());
        QTest::qWait(50);
        QCOMPARE(m_fake->calls.size(), 1);
    }

    void badNamesAreNotSent()
    {
        HostName host(client());
        host.rename(u"my pc"_s);
        QVERIFY(!host.isBusy());
        QTRY_VERIFY(host.canRename());
        QVERIFY(m_fake->calls.isEmpty());
    }

    void followsChangesMadeByOthers()
    {
        HostName host(client());
        QTRY_VERIFY(host.canRename());
        m_fake->name = u"elsewhere"_s;
        m_fake->announce(service());
        QTRY_COMPARE(host.name(), u"elsewhere"_s);
    }

    void cannotRenameWithoutTheService()
    {
        service().unregisterService(u"org.freedesktop.hostname1"_s);
        HostName host(client());
        QTest::qWait(100);
        QVERIFY(!host.canRename());
        QVERIFY(!host.name().isEmpty());
    }

    void dialog()
    {
        HostName host(client());
        const ModuleCatalog catalog({});
        Navigator navigator(&catalog);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "HostName", &host);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Navigator", &navigator);
        m_fake->announce(service());
        QTRY_COMPARE(host.name(), u"old"_s);

        QQmlEngine engine;
        KLocalization::setupLocalizedContext(&engine);
        QQuickView view(&engine, nullptr);
        view.resize(800, 600);
        QQmlComponent component(&engine);
        component.setData("import QtQuick\nimport org.plasmacenter.ui\nItem { property alias dialog: d; RenameDialog { id: d } }", QUrl());
        auto root = qobject_cast<QQuickItem *>(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        view.setContent(QUrl(), &component, root);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));

        auto dialog = root->property("dialog").value<QObject *>();
        const auto item = [dialog](const char *name) {
            return find(dialog->property("contentItem").value<QQuickItem *>(), QString::fromLatin1(name));
        };
        const auto type = [&view, &item](const char *text) {
            item("name")->setProperty("text", QString());
            for (const char *c = text; *c; ++c) {
                QTest::keyClick(&view, *c);
            }
        };
        const auto open = [dialog] {
            QMetaObject::invokeMethod(dialog, "open");
            QTRY_VERIFY(dialog->property("opened").toBool());
        };

        // It starts with the current name, which is no change.
        open();
        QCOMPARE(item("name")->property("text").toString(), u"old"_s);
        QCOMPARE(item("name")->property("selectedText").toString(), u"old"_s);
        QVERIFY(!item("accept")->isEnabled());
        type("bad name");
        QCOMPARE(item("name")->property("text").toString(), u"bad name"_s);
        QVERIFY(!item("accept")->isEnabled());
        QTest::keyClick(&view, Qt::Key_Return);
        QVERIFY(!host.isBusy());

        // Refused: it stays open and says so.
        m_fake->failure = u"org.freedesktop.DBus.Error.AccessDenied"_s;
        type("new");
        QVERIFY(item("accept")->isEnabled());
        QTest::keyClick(&view, Qt::Key_Return);
        QTRY_VERIFY(!dialog->property("error").toString().isEmpty());
        QVERIFY(dialog->property("opened").toBool());
        QVERIFY(item("name")->hasActiveFocus());

        // While the password is typed nothing can be sent twice.
        m_fake->failure.clear();
        m_fake->silent = true;
        QMetaObject::invokeMethod(item("accept"), "click");
        QTRY_COMPARE(m_fake->pending.type(), QDBusMessage::MethodCallMessage);
        QVERIFY(dialog->property("error").toString().isEmpty());
        QVERIFY(!item("accept")->isEnabled());
        QVERIFY(!item("name")->isEnabled());
        service().send(m_fake->pending.createReply());
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QCOMPARE(host.name(), u"new"_s);

        // It does not stay over another page.
        open();
        QCOMPARE(item("name")->property("text").toString(), u"new"_s);
        Q_EMIT navigator.locationChanged();
        QTRY_VERIFY(!dialog->property("visible").toBool());
    }
};

QTEST_MAIN(HostNameTest)
#include "hostnametest.moc"
