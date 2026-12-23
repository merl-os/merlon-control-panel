#include "hardwarewatcher.h"
#include "mainwindow.h"
#include "modulecatalog.h"
#include "navigator.h"
#include "skin.h"
#include "skinstyle.h"
#include "systeminfo.h"

#include <KAboutData>
#include <KCrash>
#include <KDBusService>
#include <KIconTheme>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QTextStream>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace
{
void listEntries(QTextStream &out, const ModuleCatalog &catalog, const QVariantList &entries, const QString &parents = {})
{
    for (const QVariant &item : entries) {
        const QVariantMap entry = item.toMap();
        const QString id = entry[u"id"_s].toString();
        if (entry[u"isSection"_s].toBool()) {
            const QString title = parents + entry[u"name"_s].toString();
            out << "== " << title << '\n';
            listEntries(out, catalog, catalog.entriesIn(id), title + u" › "_s);
        } else if (const Module *module = catalog.find(id)) {
            out << "  " << id << " | " << module->name << (module->known ? "" : " [unclassified]") << '\n';
        }
    }
}
}

int main(int argc, char **argv)
{
    KIconTheme::initTheme();
    QApplication app(argc, argv);

    // When running from the build directory, translations are not installed yet.
    const QDir buildLocale(QCoreApplication::applicationDirPath() + "/../locale"_L1);
    if (buildLocale.exists()) {
        KLocalizedString::addDomainLocaleDir("plasmacenter", buildLocale.absolutePath());
    }
    KLocalizedString::setApplicationDomain("plasmacenter");

    KAboutData about(u"plasmacenter"_s, i18nc("@title application name", "Settings"), u"0.1.0"_s);
    about.setOrganizationDomain("plasmacenter");
    about.setDesktopFileName(u"plasmacenter"_s);
    KAboutData::setApplicationData(about);
    QApplication::setWindowIcon(QIcon::fromTheme(u"preferences-system"_s));
    KCrash::initialize();

    SkinStyle::install();
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(u"org.kde.desktop"_s);
    }

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    parser.addPositionalArgument(u"page"_s, i18nc("@info:shell", "Module or section to open, such as kcm_kscreen or network"), u"[page]"_s);
    parser.addOption({u"list-modules"_s, i18nc("@info:shell", "List the installed modules by section and quit")});
    parser.addOption({u"screenshot"_s, i18nc("@info:shell", "Save a picture of the window to a file and quit"), u"file"_s});
    parser.process(app);
    about.processCommandLine(&parser);

    ModuleCatalog catalog(ModuleCatalog::discover(QGuiApplication::platformName()));
    if (parser.isSet(u"list-modules"_s)) {
        QTextStream out(stdout);
        listEntries(out, catalog, catalog.sections());
        return 0;
    }

    Navigator navigator(&catalog);
    SystemInfo systemInfo;
    qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Catalog", &catalog);
    qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Navigator", &navigator);
    qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "SystemInfo", &systemInfo);

    Skin skin;
    QQmlEngine engine;
    engine.addUrlInterceptor(&skin);
    KLocalization::setupLocalizedContext(&engine);

    const auto openFromArguments = [&catalog, &navigator](const QStringList &positional) {
        if (positional.isEmpty() || navigator.openModule(positional.first())) {
            return;
        }
        if (!catalog.section(positional.first()).isEmpty()) {
            navigator.openSection(positional.first());
        } else {
            qWarning().noquote() << i18nc("@info:shell", "There is no module or section called “%1”.", positional.first());
        }
    };

    if (parser.isSet(u"screenshot"_s)) {
        MainWindow window(&catalog, &navigator, &engine);
        const HardwareWatcher hardware(&catalog);
        openFromArguments(parser.positionalArguments());
        window.show();
        // Modules load their data asynchronously, so give them time to settle.
        QTimer::singleShot(2500, &window, [&] {
            const bool saved = window.grab().save(parser.value(u"screenshot"_s));
            window.close();
            QTimer::singleShot(0, &app, [saved] {
                QCoreApplication::exit(saved ? 0 : 1);
            });
        });
        return app.exec();
    }

    KDBusService service(KDBusService::Unique);
    MainWindow window(&catalog, &navigator, &engine);
    const HardwareWatcher hardware(&catalog);
    QObject::connect(&service, &KDBusService::activateRequested, &window, [&](const QStringList &arguments) {
        openFromArguments(arguments.mid(1));
        window.show();
        window.raise();
        window.activateWindow();
    });
    openFromArguments(parser.positionalArguments());
    window.show();
    return app.exec();
}
