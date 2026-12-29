#include "backdrop.h"
#include "setup.h"

#include <KIconTheme>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QApplication>
#include <QCommandLineParser>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    KIconTheme::initTheme();
    QApplication app(argc, argv);
    app.setApplicationName(u"merlos-setup"_s);
    app.setDesktopFileName(u"merlos-setup"_s);
    // Closing its window with Alt+F4 would leave the computer without an account.
    app.setQuitOnLastWindowClosed(false);
    KLocalizedString::setApplicationDomain("merlos_setup");
    if (QQuickStyle::name().isEmpty()) {
        QQuickStyle::setStyle(u"org.kde.desktop"_s); // outside Plasma
    }

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption windowed(u"windowed"_s, u"Open in a window, to try it. Nothing is changed outside of the first boot."_s);
    const QCommandLineOption page(u"page"_s, u"Start in this page."_s, u"page"_s);
    parser.addOptions({windowed, page});
    parser.process(app);

    // Without this nothing here mentions it: the linker would leave it out of the static library, and the pages, empty.
    Setup::instance();

    QQmlApplicationEngine engine;
    engine.addImageProvider(u"backdrop"_s, new Backdrop);
    KLocalization::setupLocalizedContext(&engine);
    engine.setInitialProperties({{u"windowed"_s, parser.isSet(windowed)}, {u"firstPage"_s, parser.value(page)}});
    engine.loadFromModule("org.merlos.setup", "Main");
    // The session opens the assistant of KDE when this one cannot be shown. A window without its page is of no use either.
    const QList<QObject *> windows = engine.rootObjects();
    return windows.isEmpty() || !windows.constFirst()->property("page").value<QObject *>() ? 2 : app.exec();
}
