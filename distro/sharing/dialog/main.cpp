#include "folder.h"

#include <KAboutData>
#include <KIconTheme>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

using namespace Qt::StringLiterals;

int main(int argc, char **argv)
{
    KIconTheme::initTheme();
    // With QApplication, the platform theme of Plasma chooses the style of the controls: that of the global theme.
    QApplication app(argc, argv);
    if (const QString style = QQuickStyle::name(); style.isEmpty() || style == "Fusion"_L1) {
        QQuickStyle::setStyle(u"org.kde.desktop"_s); // outside Plasma
    }

    // When running from the build directory, translations are not installed yet.
    const QDir buildLocale(QCoreApplication::applicationDirPath() + "/../locale"_L1);
    if (buildLocale.exists()) {
        KLocalizedString::addDomainLocaleDir("plasmacenter_sharing", buildLocale.absolutePath());
    }
    KLocalizedString::setApplicationDomain("plasmacenter_sharing");

    KAboutData about(u"plasmacenter-sharing"_s, i18nc("@title application name", "Shared Folders"), u"0.1.0"_s);
    about.setOrganizationDomain("plasmacenter");
    about.setLicense(KAboutLicense::GPL_V3, KAboutLicense::OrLaterVersions);
    KAboutData::setApplicationData(about);
    QApplication::setWindowIcon(QIcon::fromTheme(u"folder-network"_s));

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    parser.addPositionalArgument(u"folder"_s, i18nc("@info:shell", "Folder to share"));
    parser.process(app);
    about.processCommandLine(&parser);
    if (parser.positionalArguments().size() != 1) {
        parser.showHelp(1);
    }
    Folder::registerTypes();
    Folder::open(QDir(parser.positionalArguments().first()).absolutePath());

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    engine.loadFromModule("org.plasmacenter.sharing", "Main");
    return engine.rootObjects().isEmpty() ? 1 : QApplication::exec();
}
