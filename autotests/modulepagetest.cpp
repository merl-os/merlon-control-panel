#include "modulepage.h"
#include "modulecatalog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWidget>
#include <QRegularExpression>
#include <QTest>

#include <algorithm>

using namespace Qt::StringLiterals;

/** Longer than the time ModulePage waits before saving. */
constexpr int s_settle = 600;

class ModulePageTest : public QObject
{
    Q_OBJECT

    QQmlEngine m_engine;
    std::unique_ptr<ModulePage> m_page;

    void open(bool instant, bool dirtyOnLoad = false, bool widgetBased = false)
    {
        qApp->setProperty("fake_instant", instant);
        qApp->setProperty("fake_dirtyOnLoad", dirtyOnLoad);
        qApp->setProperty("fake_saves", 0);

        Module module;
        module.id = u"kcm_fake"_s;
        module.name = u"Fake"_s;
        module.widgetBased = widgetBased;
        module.metaData = KPluginMetaData::findPluginById(u"plasmacenter_test"_s, module.id);
        QVERIFY(module.metaData.isValid());

        m_page = std::make_unique<ModulePage>(&m_engine);
        m_page->resize(800, 600);
        m_page->show();
        m_page->open(module);
        QVERIFY(kcm());
        QTest::qWait(50); // load() is queued
    }

    static bool containsItem(const QQuickItem *parent, const QString &name)
    {
        const auto children = parent->childItems();
        return std::ranges::any_of(children, [&name](const QQuickItem *child) {
            return child->objectName() == name || containsItem(child, name);
        });
    }
    bool showsItem(const QString &name) const
    {
        const auto views = m_page->findChildren<QQuickWidget *>();
        return std::ranges::any_of(views, [&name](const QQuickWidget *view) {
            return view->rootObject() && containsItem(view->rootObject(), name);
        });
    }
    static QObject *kcm()
    {
        return qApp->property("fake_kcm").value<QObject *>();
    }
    static int saves()
    {
        return qApp->property("fake_saves").toInt();
    }
    void userClicks()
    {
        QWidget *target = m_page->childAt(400, 300);
        QVERIFY(target);
        QTest::mouseClick(target, Qt::LeftButton);
    }
    static void change()
    {
        kcm()->setProperty("needsSave", true);
    }
    QPushButton *applyButton() const
    {
        return m_page->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply);
    }

private Q_SLOTS:
    void cleanup()
    {
        m_page.reset();
    }

    void instantModuleSavesOnceAfterAChange()
    {
        open(true);
        QVERIFY(!applyButton()->isVisible());
        userClicks();
        change();
        QCOMPARE(saves(), 0);
        QTest::qWait(s_settle);
        QCOMPARE(saves(), 1);
        QVERIFY(!applyButton()->isVisible());
    }

    void openingAModuleNeverSaves()
    {
        open(true, true);
        QTest::qWait(s_settle);
        QVERIFY(m_page->confirmLeave());
        QCOMPARE(saves(), 0);
        // The changes are not the user's, but can still be applied by hand.
        QVERIFY(applyButton()->isVisible());
        applyButton()->click();
        QCOMPARE(saves(), 1);
        QVERIFY(!applyButton()->isVisible());
    }

    void leavingDoesNotLoseARecentChange()
    {
        open(true);
        userClicks();
        change();
        QVERIFY(m_page->confirmLeave());
        QCOMPARE(saves(), 1);
        QTest::qWait(s_settle);
        QCOMPARE(saves(), 1);
    }

    void closingAWidgetsModuleKeepsThePage()
    {
        Module module;
        module.id = u"kcm_fakewidgets"_s;
        module.widgetBased = true;
        module.metaData = KPluginMetaData::findPluginById(u"plasmacenter_test"_s, module.id);
        QVERIFY(module.metaData.isValid());

        QTest::failOnWarning(QRegularExpression(u"QLayout"_s));
        const QPointer<ModulePage> page = new ModulePage(&m_engine);
        page->show();
        for (int i = 0; i < 2; ++i) {
            page->open(module);
            QVERIFY(page->findChild<QLabel *>());
            QTest::qWait(20);
            page->close();
            QVERIFY(page);
            QVERIFY(!page->findChild<QLabel *>());
        }
        delete page;
    }

    void modulesThatDoNotFitTheSkinOpenWithoutIt()
    {
        Module module;
        module.id = u"kcm_fakepicky"_s;
        module.metaData = KPluginMetaData::findPluginById(u"plasmacenter_test"_s, module.id);
        QVERIFY(module.metaData.isValid());

        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"opens without the Windows 11 look"_s));
        m_page = std::make_unique<ModulePage>(&m_engine);
        m_page->show();
        m_page->open(module);
        QVERIFY(showsItem(u"originalFormLayout"_s));
    }

    void otherModulesWaitForApply_data()
    {
        QTest::addColumn<bool>("instant");
        QTest::addColumn<bool>("widgetBased");
        QTest::newRow("opted out of instant apply") << false << false;
        QTest::newRow("QtWidgets module") << true << true;
    }

    void otherModulesWaitForApply()
    {
        QFETCH(bool, instant);
        QFETCH(bool, widgetBased);
        open(instant, false, widgetBased);
        QVERIFY(applyButton()->isVisible());
        QVERIFY(!applyButton()->isEnabled());
        userClicks();
        change();
        QTest::qWait(s_settle);
        QCOMPARE(saves(), 0);
        QVERIFY(applyButton()->isEnabled());
        applyButton()->click();
        QCOMPARE(saves(), 1);
    }
};

QTEST_MAIN(ModulePageTest)
#include "modulepagetest.moc"
