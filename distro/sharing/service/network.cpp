#include "network.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QFile>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>

using namespace Qt::StringLiterals;

namespace
{
constexpr auto s_manager = "org.freedesktop.NetworkManager"_L1;
constexpr auto s_firewall = "org.fedoraproject.FirewallD1"_L1;
constexpr auto s_firewallPath = "/org/fedoraproject/FirewallD1"_L1;
constexpr auto s_properties = "org.freedesktop.DBus.Properties"_L1;

QDBusMessage ask(const QString &service, const QString &path, const QString &interface, const QString &method, const QVariantList &arguments = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setArguments(arguments);
    message.setAutoStartService(false);
    return QDBusConnection::systemBus().call(message, QDBus::Block, 5000);
}

QVariant get(const QString &path, const QString &interface, const QString &name)
{
    const QDBusMessage reply = ask(s_manager, path, s_properties, u"Get"_s, {interface.isEmpty() ? QString(s_manager) : s_manager + u'.' + interface, name});
    return reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0).value<QDBusVariant>().variant() : QVariant();
}
}

Firewall::Firewall(const QString &file, QObject *parent)
    : QObject(parent)
    , m_file(file)
{
    QFile saved(m_file);
    if (saved.open(QIODevice::ReadOnly)) {
        for (const QJsonValue &value : QJsonDocument::fromJson(saved.readAll()).array()) {
            m_openings << Opening{value[u"zone"_s].toString(), value[u"rule"_s].toString()};
        }
    }

    // A change of network says many things in a row.
    m_settle.setSingleShot(true);
    m_settle.setInterval(700);
    connect(&m_settle, &QTimer::timeout, this, &Firewall::changed);
    auto bus = QDBusConnection::systemBus();
    // Any active connection: also the addresses, which arrive later.
    bus.connect(s_manager, u"/org/freedesktop/NetworkManager"_s, s_manager, u"StateChanged"_s, &m_settle, SLOT(start()));
    bus.connect(s_manager, u"/org/freedesktop/NetworkManager"_s, s_properties, u"PropertiesChanged"_s, &m_settle, SLOT(start()));
    bus.connect(s_manager, {}, "org.freedesktop.NetworkManager.Connection.Active"_L1, u"StateChanged"_s, &m_settle, SLOT(start()));
    for (const auto &config : {u"IP4Config"_s, u"IP6Config"_s}) {
        bus.connect(s_manager, {}, s_properties, u"PropertiesChanged"_s, {s_manager + u'.' + config}, {}, &m_settle, SLOT(start()));
    }
    bus.connect(s_firewall, s_firewallPath, s_firewall, u"Reloaded"_s, this, SLOT(forget()));
    auto *watcher = new QDBusServiceWatcher(s_firewall, bus, QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, &Firewall::forget);
}

QString Firewall::subnet(const QString &address, int prefix)
{
    const QHostAddress host(address);
    if (host.protocol() == QAbstractSocket::IPv4Protocol && prefix > 0 && prefix <= 32) {
        const quint32 mask = ~quint32(0) << (32 - prefix);
        return QHostAddress(host.toIPv4Address() & mask).toString() + u'/' + QString::number(prefix);
    }
    if (host.protocol() == QAbstractSocket::IPv6Protocol && prefix > 0 && prefix <= 128) {
        Q_IPV6ADDR bytes = host.toIPv6Address();
        for (int bit = prefix; bit < 128; ++bit) {
            bytes.c[bit / 8] &= quint8(~(0x80 >> (bit % 8)));
        }
        return QHostAddress(bytes).toString() + u'/' + QString::number(prefix);
    }
    return {};
}

QList<Network> Firewall::networks()
{
    static const QStringList physical{u"802-3-ethernet"_s, u"802-11-wireless"_s, u"bond"_s, u"team"_s, u"vlan"_s};
    QList<Network> networks;
    const auto active = qdbus_cast<QList<QDBusObjectPath>>(get(u"/org/freedesktop/NetworkManager"_s, {}, u"ActiveConnections"_s));
    for (const QDBusObjectPath &connection : active) {
        const auto value = [path = connection.path()](const QString &name) {
            return get(path, u"Connection.Active"_s, name);
        };
        if (!physical.contains(value(u"Type"_s).toString())) {
            continue;
        }
        Network network{value(u"Uuid"_s).toString(), value(u"Id"_s).toString(), {}, {}};
        const auto devices = qdbus_cast<QList<QDBusObjectPath>>(value(u"Devices"_s));
        if (!devices.isEmpty()) {
            network.interface = get(devices.first().path(), u"Device"_s, u"Interface"_s).toString();
        }
        for (const auto &[property, config] : {std::pair{u"Ip4Config"_s, u"IP4Config"_s}, {u"Ip6Config"_s, u"IP6Config"_s}}) {
            const QString path = value(property).value<QDBusObjectPath>().path();
            if (path.size() < 2) {
                continue;
            }
            for (const QVariantMap &address : qdbus_cast<QList<QVariantMap>>(get(path, config, u"AddressData"_s))) {
                const QString range = subnet(address[u"address"_s].toString(), address[u"prefix"_s].toInt());
                if (!range.isEmpty() && !range.startsWith("fe80:"_L1) && !network.subnets.contains(range)) {
                    network.subnets << range;
                }
            }
        }
        if (!network.uuid.isEmpty() && !network.interface.isEmpty()) {
            networks << network;
        }
    }
    return networks;
}

QStringList Firewall::rules(const Network &network, bool withLinkLocal)
{
    QStringList subnets = network.subnets;
    if (withLinkLocal) {
        subnets << u"fe80::/64"_s;
    }
    QStringList rules;
    for (const QString &range : std::as_const(subnets)) {
        const QString family = range.contains(u':') ? u"ipv6"_s : u"ipv4"_s;
        // The folders, and the discovery that shows this computer in the network of Windows.
        for (const auto &[port, protocol] : {std::pair{u"445"_s, u"tcp"_s}, {u"5357"_s, u"tcp"_s}, {u"3702"_s, u"udp"_s}}) {
            rules << uR"(rule family="%1" source address="%2" port port="%3" protocol="%4" accept)"_s.arg(family, range, port, protocol);
        }
    }
    return rules;
}

void Firewall::open(const QStringList &uuids)
{
    const QList<Network> connected = uuids.isEmpty() ? QList<Network>() : networks();
    // The link-local addresses are the same in every network: they only tell one from another if all are allowed.
    const bool all = std::ranges::all_of(connected, [&uuids](const Network &network) {
        return uuids.contains(network.uuid);
    });
    QList<Opening> wanted;
    for (const Network &network : connected) {
        if (!uuids.contains(network.uuid)) {
            continue;
        }
        QString zone = ask(s_firewall, s_firewallPath, s_firewall + ".zone"_L1, u"getZoneOfInterface"_s, {network.interface}).arguments().value(0).toString();
        if (zone.isEmpty() || zone.contains(u' ')) { // or the text of an error
            zone = ask(s_firewall, s_firewallPath, s_firewall, u"getDefaultZone"_s).arguments().value(0).toString();
        }
        for (const QString &rule : rules(network, all)) {
            if (const Opening opening{zone, rule}; !wanted.contains(opening)) {
                wanted << opening;
            }
        }
    }

    for (const Opening &opening : std::as_const(m_openings)) {
        if (!wanted.contains(opening)) {
            ask(s_firewall, s_firewallPath, s_firewall + ".zone"_L1, u"removeRichRule"_s, {opening.zone, opening.rule});
        }
    }
    QList<Opening> opened;
    for (const Opening &opening : std::as_const(wanted)) {
        if (!m_openings.contains(opening)) {
            const QDBusMessage reply = ask(s_firewall, s_firewallPath, s_firewall + ".zone"_L1, u"addRichRule"_s, {opening.zone, opening.rule, 0});
            if (reply.type() == QDBusMessage::ErrorMessage && !reply.errorMessage().startsWith("ALREADY_ENABLED"_L1)) {
                qWarning().noquote() << "The firewall does not open:" << opening.rule << reply.errorMessage();
                continue;
            }
        }
        opened << opening;
    }
    if (opened != m_openings) {
        m_openings = opened;
        save();
    }
}

void Firewall::forget()
{
    m_openings.clear();
    save();
    m_settle.start();
}

void Firewall::save() const
{
    QJsonArray array;
    for (const Opening &opening : m_openings) {
        array << QJsonObject{{u"zone"_s, opening.zone}, {u"rule"_s, opening.rule}};
    }
    QFile file(m_file);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(array).toJson(QJsonDocument::Compact));
    }
}
