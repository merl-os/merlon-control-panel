#pragma once

#include "apps.h"
#include "inhibitors.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QObject>
#include <QTimer>

#include <chrono>

/**
 * Ends the session, in the same order as plasma-shutdown and under its name on D-Bus: the applications of X11 that
 * know how to save themselves, the list of what is open, the windows, the services and, last, the computer.
 *
 * What is ours is how the windows are closed. KWin does it for that of Plasma, and ends the session after two
 * minutes with whatever is left; here nothing is lost until the user says so.
 */
class Shutdown : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.Shutdown")
    Q_PROPERTY(Action action READ action NOTIFY changed)
    Q_PROPERTY(View view READ view NOTIFY changed)
    Q_PROPERTY(bool leaving READ isLeaving NOTIFY changed)
    /** Name of the application that the user has gone to. */
    Q_PROPERTY(QString visited READ visited NOTIFY changed)
    Q_PROPERTY(Apps *apps READ apps CONSTANT)
    Q_PROPERTY(Inhibitors *inhibitors READ inhibitors CONSTANT)
public:
    enum Action {
        Nothing,
        SignOut,
        Restart,
        ShutDown,
    };
    Q_ENUM(Action)
    enum View {
        Hidden,
        Everything, ///< the list, over the whole of every screen
        Visiting, ///< only a bar, so that an application can be used
    };
    Q_ENUM(View)

    /** What the tests change. */
    struct Settings {
        QString saver; ///< program that writes down which windows there are, to open them again
        std::chrono::milliseconds quiet{1500}; ///< how long the windows have to close before anything is shown
    };

    Shutdown(Windows *windows, const QDBusConnection &session, const QDBusConnection &system, const Settings &settings, QObject *parent = nullptr);

    Action action() const;
    View view() const;
    bool isLeaving() const;
    QString visited() const;
    Apps *apps();
    Inhibitors *inhibitors();

    /** Leaves the desktop as it was. What has already been closed stays closed. */
    Q_INVOKABLE void cancel();
    /** Without waiting for anything. Asks for a password if it is the system what does not let it. */
    Q_INVOKABLE void force();
    /** Lets the user see and use an application. It goes on by itself when it closes. */
    Q_INVOKABLE void visit(qint64 pid);
    /** Back to the list. */
    Q_INVOKABLE void resume();
    /** Nothing can be shown: from here on, KWin closes the windows, as in Plasma. */
    void giveUpShowing();

public Q_SLOTS:
    Q_SCRIPTABLE void logout();
    Q_SCRIPTABLE void logoutAndShutdown();
    Q_SCRIPTABLE void logoutAndReboot();
    Q_SCRIPTABLE void saveSession();

Q_SIGNALS:
    void changed();
    /** There is nothing left to do. */
    void finished();

private:
    void start(Action action);
    void rememberWindows();
    void closeWindows();
    void letKWinClose();
    void check();
    void leave();
    void turnOff();
    void end();
    void setView(View view);
    bool systemAllows() const;

    Windows *const m_windows;
    QDBusConnection m_session;
    QDBusConnection m_system;
    const Settings m_settings;
    Apps m_apps;
    Inhibitors m_inhibitors;
    QTimer m_reveal;
    QTimer m_check;
    Action m_action = Nothing;
    View m_view = Hidden;
    qint64 m_visited = 0;
    QString m_visitedName;
    bool m_closing = false; ///< the windows are being closed
    bool m_leaving = false;
    bool m_forced = false;
    bool m_authorized = false; ///< to shut down although the system does not let it
};
