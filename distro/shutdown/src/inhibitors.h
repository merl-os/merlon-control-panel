#pragma once

#include <QAbstractListModel>
#include <QDBusConnection>
#include <QTimer>

/** What asks the system not to shut down until it ends, such as an update that is being installed. */
class Inhibitors : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    enum Role {
        WhoRole = Qt::UserRole,
        WhyRole,
    };

    /** @p system is the bus of the system. */
    explicit Inhibitors(const QDBusConnection &system, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const;

    /** Looks now and, until stop(), every so often: systemd does not tell when they change. */
    void begin();
    void stop();
    /** Whether they have been looked at since begin(). */
    bool isKnown() const;

Q_SIGNALS:
    void countChanged();
    /** Each time that they are looked at. */
    void read();

private:
    void look();

    struct Inhibitor {
        QString who;
        QString why;
        bool operator==(const Inhibitor &) const = default;
    };
    QDBusConnection m_bus;
    QList<Inhibitor> m_list;
    QTimer m_timer;
    bool m_known = false;
};
