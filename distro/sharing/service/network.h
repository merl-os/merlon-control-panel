#pragma once

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QTimer>

/** A network this computer is connected to. */
struct Network {
    /**
     * A Wi-Fi is told by its connection. Cables usually share one, wherever they are plugged in, so they are also told by
     * their router. Empty while the router has not answered: it could be any network.
     */
    QString id;
    QString name;
    QString interface;
    QStringList subnets; ///< such as 192.168.1.0/24
    bool cable = false;
    QString router; ///< its hardware address; only of cables, and empty if there is none
};

/** An opening in the firewall. */
struct Opening {
    QString zone;
    QString rule;

    bool operator==(const Opening &) const = default;
};

/** The networks, asked to NetworkManager, and the firewall, to firewalld. */
class Firewall : public QObject
{
    Q_OBJECT

public:
    /** @p file keeps what is open, in case this program starts again. */
    explicit Firewall(const QString &file, QObject *parent = nullptr);

    /** Cable and Wi-Fi: neither VPNs nor those of virtual machines and containers. */
    static QList<Network> networks();
    /** The hardware address in what "ip -json neigh show" says; empty if it is not known. */
    static QString hardwareAddress(const QByteArray &neighbours);
    /** What has to be open so that only the computers of @p allowed can enter. */
    static QStringList rules(const Network &network, bool withLinkLocal);
    static QString subnet(const QString &address, int prefix);

    /** Leaves open only what is needed for these networks. It is never saved in the firewall: it lasts as long as it is needed. */
    void open(const QList<Network> &connected, const QStringList &allowed);

Q_SIGNALS:
    /** Another network, or a firewall that has forgotten what was open. */
    void changed();

private Q_SLOTS:
    void forget();

private:
    void save() const;

    const QString m_file;
    QList<Opening> m_openings;
    QTimer m_settle;
    QTimer m_retry; ///< while there is a router that has not answered
};
