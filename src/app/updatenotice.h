#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>

class Updates;

/**
 * Says in a notification that there is something to update, or that the system only has to restart to use what it has
 * already downloaded, without opening the window and once for each thing. A timer of systemd starts it. It takes the
 * place of the notifier of Discover, and says nothing of what the store updates.
 */
class UpdateNotice : public QObject
{
    Q_OBJECT
public:
    /** Something that can be said, once. */
    struct Fact {
        QString id; ///< changes when there is something new to say
        QString name;
        bool restart = false; ///< it is already installed
        bool operator==(const Fact &) const = default;
    };

    /** @param automatic whether the system downloads its updates by itself: then they are only worth saying once they are ready */
    UpdateNotice(Updates *updates, bool automatic, QObject *parent = nullptr);

    void start();

    static QList<Fact> facts(const QVariantList &items, const QVariantList &optionalItems, const QVariantList &versions, bool automatic);
    /** Those that have not been said. @param said ids */
    static QList<Fact> fresh(const QList<Fact> &facts, const QStringList &said);
    static QString title(const QList<Fact> &facts);
    static QString text(const QList<Fact> &facts);

Q_SIGNALS:
    void finished();

private Q_SLOTS:
    /** What lets the window come to the front. It is told before invoked(). */
    void allowed(uint id, const QString &token);
    void invoked(uint id, const QString &action);
    void closed(uint id);

private:
    void look();
    void notify(const QList<Fact> &facts, const QStringList &said);

    Updates *const m_updates;
    const bool m_automatic;
    QString m_token;
    uint m_id = 0;
    bool m_looked = false;
};
