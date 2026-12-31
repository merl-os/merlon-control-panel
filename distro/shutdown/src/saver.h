#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QStringList>

#include <functional>

/**
 * Saves from outside what is open in an application of KDE, which can be asked for it over D-Bus. There is no such
 * thing for the others: they only save when somebody presses their button.
 */
class Saver : public QObject
{
    Q_OBJECT
public:
    explicit Saver(const QDBusConnection &bus, QObject *parent = nullptr);

    struct Place {
        QString service;
        QString path;
    };
    using Places = QList<Place>;

    /** Gives the main windows with changes that are not saved. Always answers, within two seconds. */
    void unsaved(qint64 pid, const QString &application, const std::function<void(const Places &)> &answer);
    /** Tells whether it is all saved. A new document has no file yet: its application asks for a name, and this waits. */
    void save(const Places &places, const std::function<void(bool)> &answer);

private:
    struct Search;
    void search(const std::shared_ptr<Search> &search, const QString &service, const QString &path, int depth);
    void waitUntilSaved(const Places &places, int tries, const std::function<void(bool)> &answer);
    void modified(const Place &place, const std::function<void(bool)> &answer);

    QDBusConnection m_bus;
};
