#include "modulecatalog.h"
#include "modulepage.h"

#include <QCryptographicHash>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QPushButton>
#include <QQmlEngine>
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

    static QQuickItem *findOption(QQuickItem *parent)
    {
        const auto children = parent->childItems();
        for (QQuickItem *child : children) {
            if (!child->isVisible() || !child->isEnabled()) {
                continue;
            }
            const bool isOption = child->inherits("QQuickRadioButton") || child->inherits("QQuickCheckBox") || child->inherits("QQuickSwitch");
            if (isOption && !child->property("checked").toBool()) {
                return child;
            }
            if (QQuickItem *found = findOption(child)) {
                return found;
            }
        }
        return nullptr;
    }

private Q_SLOTS:
    void initTestCase()
    {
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

        QQuickItem *option = nullptr;
        QQuickWidget *view = nullptr;
        const auto views = page.findChildren<QQuickWidget *>();
        for (QQuickWidget *candidate : views) {
            option = candidate->rootObject() ? findOption(candidate->rootObject()) : nullptr;
            if (option) {
                view = candidate;
                break;
            }
        }
        QVERIFY(option);
        // Near the start of the text, which is inside the control whatever its width.
        const QPointF inside(option->property("mirrored").toBool() ? option->width() - 10 : 10, option->height() / 2);
        QTest::mouseClick(view, Qt::LeftButton, {}, option->mapToScene(inside).toPoint());
        QTRY_VERIFY(option->property("checked").toBool());
        QTRY_VERIFY2(changes(before, configuration()).contains(file), qPrintable(changes(before, configuration()).join(u' ')));
        QVERIFY(!page.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Apply)->isVisible());
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QQuickStyle::setStyle(u"org.kde.desktop"_s);
    RealModulesTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "realmodulestest.moc"
