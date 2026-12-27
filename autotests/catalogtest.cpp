#include "sections.h"
#include "testmodules.h"

#include <QDir>
#include <QJsonArray>
#include <QTest>

using namespace Qt::StringLiterals;

class CatalogTest : public QObject
{
    Q_OBJECT

    static QStringList ids(const QVariantList &entries)
    {
        QStringList result;
        for (const QVariant &entry : entries) {
            result << entry.toMap().value(u"id"_s).toString();
        }
        return result;
    }

private Q_SLOTS:
    void knownModulesUseOurSections()
    {
        // Plasma files it under "input-devices"; Windows, under System.
        const Module sound = fakeModule(u"kcm_pulseaudio"_s, u"Sound"_s, {{u"X-KDE-System-Settings-Parent-Category"_s, u"input-devices"_s}});
        QCOMPARE(sound.section, u"system"_s);
        QVERIFY(sound.known);
    }

    void unknownModulesFallBack_data()
    {
        QTest::addColumn<QString>("category");
        QTest::addColumn<QString>("section");
        QTest::newRow("mapped category") << u"network"_s << u"network"_s;
        QTest::newRow("unmapped category") << u"something-new"_s << u"system"_s;
        QTest::newRow("no category") << QString() << u"system"_s;
    }

    void unknownModulesFallBack()
    {
        QFETCH(QString, category);
        QFETCH(QString, section);
        const Module module = fakeModule(u"kcm_thirdparty"_s, u"X"_s, {{u"X-KDE-System-Settings-Parent-Category"_s, category}});
        QCOMPARE(module.section, section);
        QVERIFY(!module.known);
    }

    void windowsNamesKeepTheOnesOfPlasmaForSearching()
    {
        const ModuleCatalog catalog({fakeModule(u"kcm_kscreen"_s, u"Display Configuration"_s), fakeModule(u"kcm_thirdparty"_s, u"Something else"_s)});
        QCOMPARE(catalog.find(u"kcm_kscreen"_s)->name, u"Display"_s);
        QCOMPARE(ids(catalog.search(u"configuration"_s)), QStringList{u"kcm_kscreen"_s});
        QCOMPARE(catalog.find(u"kcm_thirdparty"_s)->name, u"Something else"_s);
    }

    void everyPlacementHasItsIcon()
    {
        const QDir icons(QStringLiteral(ICONS_DIR));
        const QDir theme(QStringLiteral(THEME_DIR));
        for (const Section &section : Sections::all()) {
            const QString file = QLatin1StringView(section.glyph) + ".svg"_L1;
            QVERIFY2(section.parent ? icons.exists(file) : theme.exists("preferences/20/"_L1 + file) || theme.exists("apps/20/"_L1 + file), section.id);
        }
        for (const QString &id : Sections::knownModules()) {
            QVERIFY2(icons.exists(Sections::place(id, {}, 0).glyph + ".svg"_L1), qPrintable(id));
        }
    }

    void everyPlacementIsARealSection()
    {
        for (const char *id : Sections::recommended()) {
            if (Sections::find(QString::fromLatin1(id))) {
                continue;
            }
            const auto placement = Sections::place(QString::fromLatin1(id), {}, 0);
            QVERIFY2(placement.known, id);
            QVERIFY2(Sections::find(placement.section), id);
        }
    }

    void hidesModulesForOtherDevicesAndPlatforms()
    {
        const auto phone = fakeMetaData(u"kcm_a"_s, u"A"_s, {}, {{u"FormFactors"_s, QJsonArray{u"handset"_s, u"tablet"_s}}});
        QVERIFY(!Module::fromMetaData(phone, u"wayland"_s));

        const auto both = fakeMetaData(u"kcm_b"_s, u"B"_s, {}, {{u"FormFactors"_s, QJsonArray{u"handset"_s, u"desktop"_s}}});
        QVERIFY(Module::fromMetaData(both, u"wayland"_s));

        const auto x11 = fakeMetaData(u"kcm_c"_s, u"C"_s, {{u"X-KDE-OnlyShowOnQtPlatforms"_s, QJsonArray{u"xcb"_s}}});
        QVERIFY(!Module::fromMetaData(x11, u"wayland"_s));
        QVERIFY(Module::fromMetaData(x11, u"xcb"_s));
    }

    void sectionsKeepOurOrderAndUnknownsGoLast()
    {
        const ModuleCatalog catalog({
            fakeModule(u"kcm_other"_s, u"Other"_s, {{u"X-KDE-System-Settings-Parent-Category"_s, u"hardware"_s}, {u"X-KDE-Weight"_s, 1}}),
            fakeModule(u"kcm_mouse"_s, u"Mouse"_s),
            fakeModule(u"kcm_bluetooth"_s, u"Bluetooth"_s),
        });
        QCOMPARE(ids(catalog.entriesIn(u"devices"_s)), QStringList({u"kcm_bluetooth"_s, u"kcm_mouse"_s, u"kcm_other"_s}));
    }

    void emptySectionsAreNotOffered()
    {
        const ModuleCatalog catalog({fakeModule(u"kcm_access"_s, u"Accessibility"_s)});
        // That of the updates has things of its own.
        QCOMPARE(ids(catalog.sections()), QStringList({u"accessibility"_s, u"update"_s}));
    }

    void sectionsInsideOthersAreReachedThroughThem()
    {
        const ModuleCatalog catalog({fakeModule(u"kcm_cpu"_s, u"CPU"_s), fakeModule(u"kcm_kscreen"_s, u"Display"_s), fakeModule(u"kcm_mouse"_s, u"Mouse"_s)});
        // Not in the sidebar, but after the modules of its parent.
        QCOMPARE(ids(catalog.sections()), QStringList({u"system"_s, u"devices"_s, u"update"_s}));
        QCOMPARE(ids(catalog.entriesIn(u"system"_s)), QStringList({u"kcm_kscreen"_s, u"about"_s}));
        QCOMPARE(ids(catalog.entriesIn(u"about"_s)), QStringList({u"kcm_cpu"_s}));
        QCOMPARE(ids(catalog.path(u"about"_s)), QStringList({u"system"_s, u"about"_s}));
        QCOMPARE(ids(catalog.entriesIn(u"devices"_s)), QStringList({u"kcm_mouse"_s}));
        QVERIFY(catalog.path(u"missing"_s).isEmpty());
    }

    void aSectionIsOfferedForWhatIsInsideIt()
    {
        const ModuleCatalog catalog({fakeModule(u"kcm_cpu"_s, u"CPU"_s)});
        QCOMPARE(ids(catalog.sections()), QStringList({u"system"_s, u"update"_s}));
        QCOMPARE(ids(catalog.search(u"cpu"_s)), QStringList({u"kcm_cpu"_s}));
        QVERIFY(ids(catalog.search(u"about"_s)).contains(u"about"_s));
        QCOMPARE(ids(catalog.search(u"hostname"_s)), QStringList({u"about"_s}));
        QVERIFY(!ids(catalog.search(u"file manager"_s)).contains(u"files"_s));
    }

    void irrelevantModulesAreNotListed()
    {
        ModuleCatalog catalog({fakeModule(u"kcm_touchpad"_s, u"Touchpad"_s), fakeModule(u"kcm_kscreen"_s, u"Display"_s)});
        int changes = 0;
        connect(&catalog, &ModuleCatalog::changed, this, [&changes] {
            ++changes;
        });
        catalog.setRelevant(u"kcm_touchpad"_s, true);
        QCOMPARE(changes, 0);
        catalog.setRelevant(u"kcm_touchpad"_s, false);
        QCOMPARE(changes, 1);
        QVERIFY(catalog.entriesIn(u"devices"_s).isEmpty());
        QCOMPARE(ids(catalog.sections()), QStringList({u"system"_s, u"update"_s}));
        QVERIFY(catalog.search(u"touchpad"_s).isEmpty());
        QVERIFY(catalog.find(u"kcm_touchpad"_s));
        catalog.setRelevant(u"kcm_touchpad"_s, true);
        QCOMPARE(ids(catalog.entriesIn(u"devices"_s)), QStringList({u"kcm_touchpad"_s}));
    }

    void informationModulesGoToAbout()
    {
        const Module module = fakeModule(u"kcm_newinfo"_s, u"X"_s, {{u"X-KDE-KInfoCenter-Category"_s, u"device_information"_s}});
        QCOMPARE(module.section, u"about"_s);
    }

    void everyParentIsASidebarSection()
    {
        for (const Section &section : Sections::all()) {
            if (section.parent) {
                const Section *parent = Sections::find(QString::fromLatin1(section.parent));
                QVERIFY2(parent && !parent->parent, section.id);
            }
        }
    }

    void search()
    {
        const ModuleCatalog catalog({
            fakeModule(u"kcm_light"_s, u"Luz nocturna"_s, {{u"X-KDE-Keywords"_s, u"energía,pantalla"_s}}),
            fakeModule(u"kcm_screen"_s, u"Configuración de la pantalla"_s),
            fakeModule(u"kcm_energy"_s, u"Gestión de energía"_s),
            fakeModule(u"kcm_locker"_s, u"Pantalla de bloqueo"_s),
        });
        // Prefix of the name, then name, then keywords.
        QCOMPARE(ids(catalog.search(u"pantalla"_s)), QStringList({u"kcm_locker"_s, u"kcm_screen"_s, u"kcm_light"_s}));
        // Accents and case do not matter, and every word has to match.
        QCOMPARE(ids(catalog.search(u"ENERGIA gestion"_s)), QStringList({u"kcm_energy"_s}));
        QVERIFY(catalog.search(u"zzz"_s).isEmpty());
        QVERIFY(catalog.search(u"  "_s).isEmpty());
    }
};

QTEST_GUILESS_MAIN(CatalogTest)
#include "catalogtest.moc"
