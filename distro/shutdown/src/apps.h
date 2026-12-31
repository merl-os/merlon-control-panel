#pragma once

#include "saver.h"
#include "windows.h"

#include <QAbstractListModel>
#include <QTimer>

#include <chrono>
#include <vector>

/** The applications that still have a window, and what can be done with each one so that the session can end. */
class Apps : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    /** How many can be saved from here. */
    Q_PROPERTY(int savable READ savable NOTIFY savableChanged)
public:
    enum State {
        Closing, ///< it has just been asked
        Unsaved, ///< it has not been asked, because it would lose something or would ask in turn
        Asking, ///< it has opened a dialog
        Open, ///< it has been asked and it is still there
        NotResponding,
        Saving,
        Ending, ///< by force
    };
    Q_ENUM(State)
    enum Role {
        NameRole = Qt::UserRole,
        TitleRole,
        IconRole,
        StateRole,
        SavableRole,
        PidRole,
    };

    Apps(Windows *windows, const QDBusConnection &bus, QObject *parent = nullptr);
    ~Apps() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const;
    int savable() const;

    /** Asks all of them to close, also those that open from now on. Those with changes that are not saved, only if it is known, are left. */
    void begin();
    /** Asks no more. */
    void stop();
    /** Looks at all of them as if they were new, after the user has been in one of them. */
    void again();
    bool contains(qint64 pid) const;
    QString nameOf(qint64 pid) const;

    Q_INVOKABLE void close(qint64 pid);
    /** Saves it and closes it. needsUser() if it cannot do it alone. */
    Q_INVOKABLE void save(qint64 pid);
    Q_INVOKABLE void saveAll();
    /** Without saving anything: first asking the process to end, and then without asking. */
    Q_INVOKABLE void end(qint64 pid);
    void endAll();
    /** Its last dialog, if it has one, to the front. */
    void activate(qint64 pid);

    /** For the tests, which have less patience. */
    std::chrono::milliseconds patience{5000}; ///< until one that has been asked is told as still open
    std::chrono::milliseconds mercy{3000}; ///< between asking the process to end and ending it

Q_SIGNALS:
    void countChanged();
    void savableChanged();
    /** Only the user can go on: a new document needs a name, for example. */
    void needsUser(qint64 pid);

private:
    struct App;
    void read();
    void look(App &app);
    void update(App &app);
    void ask(App &app);
    App *find(qint64 pid) const;

    Windows *const m_windows;
    Saver *const m_saver;
    std::vector<std::unique_ptr<App>> m_apps;
    bool m_asking = false;
    int m_savable = 0;
};
