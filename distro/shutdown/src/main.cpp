#include "plasmawindows.h"
#include "screens.h"
#include "shutdown.h"

#include <KIconTheme>
#include <KLocalizedString>

#include <QApplication>
#include <QDBusConnection>
#include <QOpenGLContext>
#include <QQuickWindow>

using namespace Qt::StringLiterals;

/**
 * D-Bus starts it when somebody asks for org.kde.Shutdown (logout-screen.sh). If it ends before taking that name,
 * for whatever reason, plasma-shutdown is started instead: signing out has to be always possible.
 */
int main(int argc, char *argv[])
{
    // It is not one of the applications to be closed.
    QCoreApplication::setAttribute(Qt::AA_DisableSessionManager);
    KIconTheme::initTheme();
    QQuickWindow::setDefaultAlphaBuffer(true);
    QApplication app(argc, argv);
    app.setApplicationName(u"merlos-shutdown"_s);
    app.setDesktopFileName(u"org.merlos.shutdown"_s);
    app.setQuitOnLastWindowClosed(false);
    app.setQuitLockEnabled(false);
    KLocalizedString::setApplicationDomain("merlos_shutdown");
    if (QOpenGLContext context; !context.create()) {
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    }

    PlasmaWindows windows;
    Shutdown shutdown(&windows, QDBusConnection::sessionBus(), QDBusConnection::systemBus(), {.saver = u"/usr/libexec/plasma-fallback-session-save"_s});
    const Screens screens(&shutdown);
    QObject::connect(&shutdown, &Shutdown::finished, &app, &QCoreApplication::quit, Qt::QueuedConnection);

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(u"/Shutdown"_s, &shutdown, QDBusConnection::ExportScriptableSlots) || !bus.registerService(u"org.kde.Shutdown"_s)) {
        return 1;
    }
    return app.exec();
}
