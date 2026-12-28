#pragma once

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QStringList>
#include <QTimer>

/** A network this computer is connected to. */
struct Network {
    QString uuid;
    QString name;
    QString interface;
    QStringList subnets; ///< such as 192.168.1.0/24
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
    /** What has to be open so that only the computers of @p allowed can enter. */
    static QStringList rules(const Network &network, bool withLinkLocal);
    static QString subnet(const QString &address, int prefix);

    /** Leaves open only what is needed for these networks. It is never saved in the firewall: it lasts as long as it is needed. */
    void open(const QStringList &uuids);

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
};
