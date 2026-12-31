#pragma once

#include <QList>
#include <QObject>
#include <QString>

struct Window {
    QString id = {};
    qint64 pid = 0;
    QString application = {}; ///< id of its .desktop file
    QString title = {};
    QString parent = {}; ///< id of the window that it is a dialog of, if any
    qint64 notResponding = 0; ///< process that does not respond: that of the window, or another if it is the warning of KWin
};

/** The windows that are open. Only an interface, so that the tests can have their own. */
class Windows : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
    /** Whether it is known which ones there are: without permission from KWin, it is not. */
    virtual bool isAvailable() const = 0;
    /** Those of the desktop itself are left out. */
    virtual QList<Window> list() const = 0;
    /** Asks it to close, as its button does: it can ask the user something first. */
    virtual void close(const QString &id) = 0;
    virtual void activate(const QString &id) = 0;

Q_SIGNALS:
    void changed();
};
