#include "navigator.h"
#include "testmodules.h"

#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class NavigatorTest : public QObject
{
    Q_OBJECT

    const ModuleCatalog m_catalog{
        {fakeModule(u"kcm_mouse"_s, u"Mouse"_s), fakeModule(u"kcm_keyboard"_s, u"Keyboard"_s), fakeModule(u"kcm_kscreen"_s, u"Display"_s)}};

private Q_SLOTS:
    void openingAModuleSelectsItsSection()
    {
        Navigator navigator(&m_catalog);
        QVERIFY(navigator.openModule(u"kcm_mouse"_s));
        QCOMPARE(navigator.section(), u"devices"_s);
        QCOMPARE(navigator.module(), u"kcm_mouse"_s);
    }

    void aSectionWithASingleModuleOpensIt()
    {
        const ModuleCatalog catalog(
            {fakeModule(u"kcm_access"_s, u"Accessibility"_s), fakeModule(u"kcm_updates"_s, u"Updates"_s), fakeModule(u"kcm_cpu"_s, u"CPU"_s)});
        Navigator navigator(&catalog);
        navigator.openSection(u"accessibility"_s);
        QCOMPARE(navigator.module(), u"kcm_access"_s);
        // But not if what it has is another section, or if there is more than modules in it.
        for (const QString &id : {u"system"_s, u"update"_s}) {
            navigator.openSection(id);
            QCOMPARE(navigator.section(), id);
            QVERIFY(navigator.module().isEmpty());
        }
    }

    void backLeavesTheSubpagesFirst()
    {
        const ModuleCatalog catalog({fakeModule(u"kcm_keyboard"_s, u"Keyboard"_s)});
        Navigator navigator(&catalog);
        QList<int> requests;
        connect(&navigator, &Navigator::subpageRequested, this, [&](int depth) {
            requests << depth;
        });
        navigator.openModule(u"kcm_keyboard"_s);
        navigator.setSubpages({u"Bindings"_s, u"Switching"_s});

        // It is the module that moves, and it may refuse to.
        navigator.back();
        QCOMPARE(requests, QList<int>({1}));
        QCOMPARE(navigator.module(), u"kcm_keyboard"_s);
        QCOMPARE(navigator.subpages().size(), 2);

        // Opening it again goes to its first page.
        navigator.openModule(u"kcm_keyboard"_s);
        QCOMPARE(requests, QList<int>({1, 0}));

        navigator.setSubpages({});
        navigator.back();
        QVERIFY(navigator.module().isEmpty());
        QCOMPARE(requests.size(), 2);
    }

    void leavingAModuleForgetsItsSubpages()
    {
        const ModuleCatalog catalog({fakeModule(u"kcm_keyboard"_s, u"Keyboard"_s)});
        Navigator navigator(&catalog);
        navigator.openModule(u"kcm_keyboard"_s);
        navigator.setSubpages({u"Bindings"_s});
        navigator.openHome();
        QVERIFY(navigator.subpages().isEmpty());
        QVERIFY(navigator.canGoBack());
    }

    void unknownModuleChangesNothing()
    {
        Navigator navigator(&m_catalog);
        QSignalSpy spy(&navigator, &Navigator::locationChanged);
        QVERIFY(!navigator.openModule(u"kcm_missing"_s));
        QCOMPARE(spy.count(), 0);
        QVERIFY(!navigator.canGoBack());
    }

    void backWalksTheHistory()
    {
        Navigator navigator(&m_catalog);
        navigator.openSection(u"devices"_s);
        navigator.openSection(u"devices"_s); // the same page is not added twice
        navigator.openModule(u"kcm_mouse"_s);
        navigator.back();
        QCOMPARE(navigator.section(), u"devices"_s);
        QVERIFY(navigator.module().isEmpty());
        navigator.back();
        QVERIFY(navigator.section().isEmpty());
        QVERIFY(!navigator.canGoBack());
    }

    void guardOnlyProtectsOpenModules()
    {
        Navigator navigator(&m_catalog);
        int asked = 0;
        navigator.setLeaveGuard([&asked] {
            ++asked;
            return false;
        });
        navigator.openSection(u"devices"_s);
        navigator.openModule(u"kcm_mouse"_s);
        QCOMPARE(asked, 0);

        navigator.openHome();
        navigator.back();
        QCOMPARE(asked, 2);
        QCOMPARE(navigator.module(), u"kcm_mouse"_s);

        // Opening what is already open is not leaving it.
        navigator.openModule(u"kcm_mouse"_s);
        QCOMPARE(asked, 2);
    }

    void searchIsClosedByNavigatingOrGoingBack()
    {
        Navigator navigator(&m_catalog);
        navigator.openModule(u"kcm_mouse"_s);
        navigator.setQuery(u"mo"_s);
        navigator.back();
        QVERIFY(navigator.query().isEmpty());
        QCOMPARE(navigator.module(), u"kcm_mouse"_s);

        navigator.setQuery(u"mo"_s);
        navigator.openModule(u"kcm_mouse"_s);
        QVERIFY(navigator.query().isEmpty());
    }
};

QTEST_GUILESS_MAIN(NavigatorTest)
#include "navigatortest.moc"
