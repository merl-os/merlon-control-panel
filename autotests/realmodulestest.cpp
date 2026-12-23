#include "formcards.h"
#include "mainwindow.h"
#include "modulepage.h"
#include "singletons.h"
#include "skinstyle.h"

#include <KCModule>
#include <KLocalizedQmlContext>
#include <QCryptographicHash>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QPushButton>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWidget>
#include <QStandardPaths>
#include <QTest>

using namespace Qt::StringLiterals;

/**
 * Opens the modules installed on this computer and looks at what they write. It changes
 * settings, so it only runs inside scripts/sandbox.sh, where $HOME is disposable:
 *
 *   scripts/realmodules.sh <output folder>
 */
class RealModulesTest : public QObject
{
    Q_OBJECT

    using Snapshot = QMap<QString, QByteArray>;

    const QList<Module> m_modules = ModuleCatalog::discover(u"wayland"_s);
    Singletons m_singletons{m_modules};
    QQmlEngine m_engine;

    static Snapshot configuration()
    {
        Snapshot result;
        QDirIterator files(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            QFile file(files.next());
            if (file.open(QIODevice::ReadOnly)) {
                result.insert(file.fileName(), QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha1));
            }
        }
        return result;
    }

    static QStringList changes(const Snapshot &before, const Snapshot &after)
    {
        QStringList result;
        for (auto it = after.cbegin(); it != after.cend(); ++it) {
            if (before.value(it.key()) != it.value()) {
                result << QFileInfo(it.key()).fileName();
            }
        }
        return result;
    }

    /** The first enabled item on screen that fulfills the condition. */
    template<typename Condition>
    static QQuickItem *findItem(QQuickItem *parent, const Condition &condition)
    {
        const auto children = parent ? parent->childItems() : QList<QQuickItem *>();
        for (QQuickItem *child : children) {
            if (!child->isVisible() || !child->isEnabled()) {
                continue;
            }
            if (condition(child)) {
                return child;
            }
            if (QQuickItem *found = findItem(child, condition)) {
                return found;
            }
        }
        return nullptr;
    }

    static bool isUncheckedOption(const QQuickItem *item)
    {
        const bool isOption = item->inherits("QQuickRadioButton") || item->inherits("QQuickCheckBox") || item->inherits("QQuickSwitch");
        return isOption && !item->property("checked").toBool();
    }

    /** Near the start of the control, where its text or indicator is whatever its width. */
    static void click(QQuickWidget *view, const QQuickItem *item)
    {
        const QPointF inside(item->property("mirrored").toBool() ? item->width() - 10 : 10, item->height() / 2);
        QTest::mouseClick(view, Qt::LeftButton, {}, item->mapToScene(inside).toPoint());
    }

    /** The view of the module, as opposed to the one of our header. */
    static QQuickWidget *moduleView(const ModulePage &page)
    {
        const auto views = page.findChildren<QQuickWidget *>();
        const auto it = std::ranges::find_if(views, [](const QQuickWidget *view) {
            return view->rootObject() && view->rootObject()->property("pageStack").isValid();
        });
        return it == views.end() ? nullptr : *it;
    }

private Q_SLOTS:
    void initTestCase()
    {
        KLocalization::setupLocalizedContext(&m_engine);
        if (!qEnvironmentVariableIsSet("PLASMACENTER_SANDBOX")) {
            QSKIP("Only inside scripts/sandbox.sh: it changes settings");
        }
        QVERIFY(!m_modules.isEmpty());
    }

    void openingAModuleWritesNothing_data()
    {
        QTest::addColumn<QString>("id");
        for (const Module &module : m_modules) {
            QTest::newRow(qPrintable(module.id)) << module.id;
        }
    }

    void openingAModuleWritesNothing()
    {
        QFETCH(QString, id);
        // These do it on their own, with kcmshell6 too: some fill in their first
        // configuration, and others start services that do.
        static const QStringList
            exceptions{u"kcm_access"_s, u"kcm_cddb"_s, u"kcm_disks"_s, u"kcm_dolphingeneral"_s, u"kcm_kaccounts"_s, u"kcm_krdpserver"_s, u"kcm_style"_s};
        if (exceptions.contains(id)) {
            QSKIP("The module itself writes when it is opened");
        }
        const auto module = std::ranges::find(m_modules, id, &Module::id);
        const Snapshot before = configuration();
        {
            ModulePage page(&m_engine);
            page.resize(900, 700);
            page.show();
            page.open(*module);
            QTest::qWait(700);
            QVERIFY(page.confirmLeave());
        }
        const QStringList written = changes(before, configuration());
        QVERIFY2(written.isEmpty(), qPrintable(written.join(u' ')));
    }

    void changesAreSavedAtOnce_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<QString>("file");
        QTest::newRow("KRunner") << u"kcm_krunnersettings"_s << u"krunnerrc"_s;
        QTest::newRow("general behavior") << u"kcm_workspace"_s << u"kdeglobals"_s;
        QTest::newRow("window behavior") << u"kcm_kwinoptions"_s << u"kwinrc"_s;
        QTest::newRow("session") << u"kcm_smserver"_s << u"ksmserverrc"_s;
    }

    void changesAreSavedAtOnce()
    {
        QFETCH(QString, id);
        QFETCH(QString, file);
        const auto module = std::ranges::find(m_modules, id, &Module::id);
        QVERIFY(module != m_modules.end());

        ModulePage page(&m_engine);
        page.resize(900, 700);
        page.show();
        page.open(*module);
        QTest::qWait(700);
        const Snapshot before = configuration();

        QQuickWidget *view = moduleView(page);
        QVERIFY(view);
        const QQuickItem *option = findItem(view->rootObject(), isUncheckedOption);
        QVERIFY(option);
        click(view, option);
        QTRY_VERIFY(option->property("checked").toBool());
        QTRY_VERIFY2(changes(before, configuration()).contains(file), qPrintable(changes(before, configuration()).join(u' ')));
        QVERIFY(!page.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply)->isVisible());
    }

    /** Some modules are only meant to be opened from others: here, from the button of their row. */
    void pluginSettingsOpenFromTheirList_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<QString>("icon");
        QTest::newRow("effect") << u"kcm_kwin_effects"_s << u"configure"_s;
        QTest::newRow("runner") << u"kcm_plasmasearch"_s << u"configure-symbolic"_s;
        QTest::newRow("decoration") << u"kcm_kwindecoration"_s << u"edit-entry"_s;
    }

    void pluginSettingsOpenFromTheirList()
    {
        QFETCH(QString, id);
        QFETCH(QString, icon);
        const auto module = std::ranges::find(m_modules, id, &Module::id);
        QVERIFY(module != m_modules.end());
        ModulePage page(&m_engine);
        page.resize(900, 700);
        page.show();
        page.open(*module);
        QTest::qWait(700);

        QQuickWidget *view = moduleView(page);
        QVERIFY(view);
        QQuickItem *list = findItem(view->rootObject(), [](const QQuickItem *item) {
            return (item->inherits("QQuickListView") || item->inherits("QQuickGridView")) && item->height() > 200;
        });
        QVERIFY(list);
        const auto isWanted = [&](QQuickItem *item) {
            const QPointF position = item->mapToItem(list, QPointF());
            return item->inherits("QQuickAbstractButton") && QQmlProperty(item, u"icon.name"_s).read().toString() == icon && position.y() >= 0
                && position.y() + item->height() <= list->height();
        };
        const QQuickItem *button = nullptr;
        for (int step = 0; step < 30 && !button; ++step) {
            if (list->inherits("QQuickGridView")) {
                // Its buttons only show up in the chosen item.
                QTest::mouseClick(view, Qt::LeftButton, {}, list->mapToScene(QPointF(list->width() / 4, 60)).toPoint());
            }
            QTest::qWait(60);
            button = findItem(list, isWanted);
            if (!button && list->inherits("QQuickListView")) {
                list->setProperty("contentY", list->property("contentY").toReal() + 200);
            }
        }
        QVERIFY(button);

        click(view, button);
        const auto dialog = []() -> QDialog * {
            const auto widgets = QApplication::topLevelWidgets();
            for (QWidget *widget : widgets) {
                if (const auto found = qobject_cast<QDialog *>(widget); found && found->isVisible()) {
                    return found;
                }
            }
            return nullptr;
        };
        QTRY_VERIFY(dialog());
        QTest::qWait(600);
        QVERIFY(dialog()->findChild<KCModule *>());
        dialog()->grab().save(id + u"-plugin.png"_s);
        dialog()->close();
    }

    void searchResultsSayWhereTheyAre()
    {
        QQuickWidget view(&m_engine, nullptr);
        view.setResizeMode(QQuickWidget::SizeRootObjectToView);
        view.loadFromModule("org.plasmacenter.ui", "Pages");
        view.resize(900, 700);
        view.show();
        m_singletons.navigator.setQuery(m_singletons.catalog.find(u"kcm_trash"_s)->name);
        const auto isPath = [](const QQuickItem *item) {
            return item->inherits("QQuickText") && item->property("text").toString().contains(u" › "_s);
        };
        QTRY_VERIFY(findItem(view.rootObject(), isPath));
        QTest::qWait(300);
        view.grab().save(u"search.png"_s);
        m_singletons.navigator.setQuery({});
        QTRY_VERIFY(!findItem(view.rootObject(), isPath));
    }

    void subpagesArePartOfOurNavigation_data()
    {
        QTest::addColumn<QString>("id");
        QTest::newRow("from a list") << u"kcm_regionandlang"_s;
        QTest::newRow("from the tool bar") << u"kcm_keyboard"_s;
        QTest::newRow("from the tool bar, with buttons there") << u"kcm_screenlocker"_s;
    }

    void subpagesArePartOfOurNavigation()
    {
        QFETCH(QString, id);
        Navigator &navigator = m_singletons.navigator;
        const Module *module = m_singletons.catalog.find(id);
        QVERIFY(module);
        MainWindow window(&m_singletons.catalog, &navigator, &m_engine);
        window.resize(1200, 760);
        window.show();
        navigator.openModule(id);
        const auto page = window.findChild<ModulePage *>();
        QTest::qWait(700);

        QQuickWidget *view = moduleView(*page);
        QVERIFY(view);
        const auto stack = view->rootObject()->property("pageStack").value<QQuickItem *>();
        QVERIFY(stack);
        // The first one in the page is our header.
        QQuickWidget *header = page->findChild<QQuickWidget *>(Qt::FindDirectChildrenOnly);
        QVERIFY(header && header != view);
        const auto findText = [](const QQuickWidget *where, const QString &text) {
            return findItem(where->rootObject(), [&text](const QQuickItem *item) {
                return item->inherits("QQuickText") && item->property("text").toString() == text;
            });
        };
        const auto findBackButton = [](const QQuickWidget *where) {
            return findItem(where->rootObject(), [](QQuickItem *item) {
                return item->inherits("QQuickAbstractButton") && QQmlProperty(item, u"icon.name"_s).read().toString().startsWith("go-previous"_L1);
            });
        };
        QVERIFY(!findText(view, module->name));
        QVERIFY(navigator.subpages().isEmpty());

        const auto openSubpage = [&] {
            // The first button with a text, wherever it is.
            const QQuickItem *button = findItem(view->rootObject(), [](const QQuickItem *item) {
                return item->inherits("QQuickAbstractButton") && !item->inherits("QQuickItemDelegate") && !item->inherits("QQuickComboBox")
                    && !item->property("text").toString().isEmpty() && item->width() > 60;
            });
            if (button) {
                click(view, button);
            }
        };
        openSubpage();
        QTRY_COMPARE(navigator.subpages().size(), 1);
        QTest::qWait(500);
        const QString title = navigator.subpages().constFirst();
        QVERIFY(!title.isEmpty());
        const QImage picture = window.grab().toImage();
        picture.save(u"subpage-"_s + id + u".png"_s);
        QVERIFY(findText(header, title));
        QVERIFY(!findBackButton(view));
        // The same background all over the page, instead of a darker one behind the lists. The
        // grid of wallpapers in the lock screen is not the module's, and has its own.
        const int margin = view->mapTo(&window, QPoint(4, 0)).x();
        QEXPECT_FAIL("from the tool bar, with buttons there", "Backdrop of Plasma's wallpaper plugin", Continue);
        QCOMPARE(picture.pixelColor(margin, picture.height() * 2 / 3), picture.pixelColor(margin, picture.height() - 4));

        QQuickWidget *sidebar = window.findChild<QQuickWidget *>(Qt::FindDirectChildrenOnly);
        const QQuickItem *back = findItem(sidebar->rootObject(), [](const QQuickItem *item) {
            return item->objectName() == "back"_L1;
        });
        QVERIFY(back);
        click(sidebar, back);
        QTRY_VERIFY(navigator.subpages().isEmpty());
        QCOMPARE(navigator.module(), id);
        QCOMPARE(stack->property("currentIndex").toInt(), 0);
        QTest::qWait(500);
        QVERIFY(!findText(view, module->name));

        // Also from the name of the module, among the breadcrumbs.
        openSubpage();
        QTRY_COMPARE(navigator.subpages().size(), 1);
        QTest::qWait(300);
        const QQuickItem *name = findText(header, module->name);
        QVERIFY(name);
        click(header, name);
        QTRY_VERIFY(navigator.subpages().isEmpty());
        QCOMPARE(navigator.module(), id);

        navigator.back();
        QVERIFY(navigator.module().isEmpty());
        navigator.openHome();
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QQuickStyle::setStyle(u"org.kde.desktop"_s);
    SkinStyle::install();
    FormCards::installOnDialogs();
    RealModulesTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "realmodulestest.moc"
