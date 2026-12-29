#include "sharing.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostInfo>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QSaveFile>

#include <fcntl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace
{
struct Subject {
    QString kind;
    QVariantMap details;
};
QDBusArgument &operator<<(QDBusArgument &argument, const Subject &subject)
{
    argument.beginStructure();
    argument << subject.kind << subject.details;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, Subject &subject)
{
    argument.beginStructure();
    argument >> subject.kind >> subject.details;
    argument.endStructure();
    return argument;
}

bool write(const QString &path, const QByteArray &content, mode_t mode)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Cannot write" << path << file.errorString();
        return false;
    }
    ::fchmod(file.handle(), mode);
    file.write(content);
    return file.commit();
}

QByteArray contents(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

/** The type SELinux gives to a folder. */
QString seType(const QString &path)
{
    char context[512];
    const ssize_t size = getxattr(QFile::encodeName(path).constData(), "security.selinux", context, sizeof(context) - 1);
    return size > 0 ? QString::fromLatin1(context, size).section(u':', 2, 2) : QString();
}

/** What Samba needs to be allowed to reach a folder. */
QString booleanFor(const QString &type)
{
    if (type.isEmpty() || type == "samba_share_t"_L1) {
        return {};
    }
    if (type == "fusefs_t"_L1) {
        return u"samba_share_fusefs"_s;
    }
    if (type == "nfs_t"_L1) {
        return u"samba_share_nfs"_s;
    }
    static const QStringList ofHome{u"user_home_t"_s, u"data_home_t"_s, u"audio_home_t"_s, u"user_home_dir_t"_s, u"home_bin_t"_s};
    return ofHome.contains(type) ? u"samba_enable_home_dirs"_s : u"samba_export_all_rw"_s;
}

/** The real path of a folder, without links. Empty if that person cannot open it. */
QString openedBy(const Person &person, const QString &path)
{
    const As as(person);
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const int folder = canonical.isEmpty() ? -1 : ::open(QFile::encodeName(canonical).constData(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (folder < 0) {
        return {};
    }
    ::close(folder);
    return canonical;
}

QString configurationFile(const Places &places)
{
    return places.samba + "/plasmacenter-shares.conf"_L1;
}
}
Q_DECLARE_METATYPE(Subject)

Sharing::Sharing(const Places &places, Runner run, People people, Groups groups, Networks networks, QObject *parent)
    : QObject(parent)
    , m_places(places)
    , m_run(run)
    , m_people(std::move(people))
    , m_groups(std::move(groups))
    , m_connected(std::move(networks))
    , m_samba(run)
    , m_firewall(places.run + "/openings.json"_L1)
{
    qDBusRegisterMetaType<Subject>();
    qDBusRegisterMetaType<QMap<QString, QString>>();

    m_preparedEnds.setSingleShot(true);
    m_preparedEnds.setInterval(5 * 60 * 1000);
    connect(&m_preparedEnds, &QTimer::timeout, this, [this] {
        dropPrepared();
        applyAccounts(m_people());
    });
    // The programs that change it replace it, in several steps.
    m_passwordsChanged.setSingleShot(true);
    m_passwordsChanged.setInterval(500);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_passwordsChanged, qOverload<>(&QTimer::start));
    connect(&m_passwordsChanged, &QTimer::timeout, this, [this] {
        watchPasswords();
        apply();
        Q_EMIT Changed();
    });
    connect(&m_firewall, &Firewall::changed, this, [this] {
        applyNetworks();
        Q_EMIT Changed();
    });

    load();
    listen();
    watchPasswords();
}

bool Sharing::isNeeded() const
{
    return !m_shares.isEmpty() || !m_prepared.isEmpty();
}

bool Sharing::run(const QString &program, const QStringList &arguments, QByteArray *output) const
{
    return m_run(program, arguments, {}, output);
}

QMap<QString, QStringList> Sharing::groupMembers(const QList<Person> &people) const
{
    QMap<QString, QStringList> members;
    for (const Group &group : m_groups(people)) {
        members[group.name] = group.members;
    }
    return members;
}

bool Sharing::isAlone() const
{
    return !m_sambaWasInUse;
}

void Sharing::load()
{
    const QJsonObject state = QJsonDocument::fromJson(contents(m_places.state + "/state.json"_L1)).object();
    m_shares = ::Shares::fromJson(state[u"shares"_s].toArray());
    m_sambaWasInUse = state[u"sambaWasInUse"_s].toBool();
    for (const QJsonValue &boolean : state[u"booleans"_s].toArray()) {
        m_booleans << boolean.toString();
    }
    const QJsonObject networks = state[u"networks"_s].toObject();
    for (auto it = networks.begin(); it != networks.end(); ++it) {
        m_networks[it.key()] = AllowedNetwork{it.value()[u"name"_s].toString(), it.value()[u"cable"_s].toBool(), it.value()[u"router"_s].toString()};
    }
    const QJsonObject accounts = state[u"accounts"_s].toObject();
    for (auto it = accounts.begin(); it != accounts.end(); ++it) {
        m_accounts[it.key()] = Account{it.value()[u"fingerprint"_s].toString(), it.value()[u"adopted"_s].toBool()};
    }
}

void Sharing::save() const
{
    QJsonObject networks;
    for (const auto &[id, network] : m_networks.asKeyValueRange()) {
        networks[id] = QJsonObject{{u"name"_s, network.name}, {u"cable"_s, network.cable}, {u"router"_s, network.router}};
    }
    QJsonObject accounts;
    for (const auto &[name, account] : m_accounts.asKeyValueRange()) {
        accounts[name] = QJsonObject{{u"fingerprint"_s, account.fingerprint}, {u"adopted"_s, account.adopted}};
    }
    const QJsonObject state{{u"shares"_s, ::Shares::toJson(m_shares)},
                            {u"sambaWasInUse"_s, m_sambaWasInUse},
                            {u"booleans"_s, QJsonArray::fromStringList(m_booleans)},
                            {u"networks"_s, networks},
                            {u"accounts"_s, accounts}};
    write(m_places.state + "/state.json"_L1, QJsonDocument(state).toJson(), 0600);
}

bool Sharing::apply()
{
    const QList<Person> people = m_people();
    // Accounts that are gone. Another one with the same name must not find what was given to them.
    if (!people.isEmpty()) {
        m_shares.removeIf([&people](const SharedFolder &share) {
            return !Accounts::find(people, share.owner);
        });
        const QMap<QString, QStringList> groups = groupMembers(people);
        for (SharedFolder &share : m_shares) {
            share.access.removeIf([&](const auto &entry) {
                const QString &key = entry.key();
                return key != ::Shares::s_everyone && (::Shares::isGroup(key) ? !groups.contains(key.sliced(1)) : !Accounts::find(people, key));
            });
        }
    }
    const bool changed = applyConfiguration();
    applyAccounts(people);
    applySecurity();
    save();
    const bool running = applyServices(changed);
    applyNetworks();
    return running;
}

void Sharing::applyNetworks()
{
    m_firewall.open(m_shares.isEmpty() ? QList<Network>() : m_connected(), m_networks.keys());
}

bool Sharing::applyConfiguration()
{
    const QString file = configurationFile(m_places);
    if (m_shares.isEmpty() && !QFile::exists(file)) {
        return false;
    }
    const QByteArray wanted = ::Shares::configuration(m_shares, isAlone());
    if (!m_shares.isEmpty()) {
        const QString main = m_places.samba + "/smb.conf"_L1;
        const QByteArray before = contents(main);
        if (const QByteArray after = ::Shares::withInclude(before, file); after != before) {
            write(main, after, 0644);
        }
    }
    return contents(file) != wanted && write(file, wanted, 0644);
}

void Sharing::applyAccounts(const QList<Person> &people)
{
    QStringList everyone;
    for (const Person &person : people) {
        everyone << person.name;
    }
    const QStringList needed = ::Shares::accounts(m_shares, everyone, groupMembers(people));
    for (const QString &name : m_accounts.keys()) {
        if (!needed.contains(name)) {
            if (!m_accounts[name].adopted) {
                m_samba.remove(name);
            }
            m_accounts.remove(name);
        }
    }
    for (const QString &name : needed) {
        const Person *person = Accounts::find(people, name);
        if (!person) {
            continue;
        }
        if (!m_accounts.contains(name)) {
            m_accounts[name].adopted = m_samba.exists(name);
        } else if (Account &account = m_accounts[name]; !account.fingerprint.isEmpty() && account.fingerprint != person->fingerprint()) {
            // It was changed without us seeing the new one. The old one must stop working.
            m_samba.disable(name);
            account.fingerprint.clear();
        }
    }

    // Those the sign-in module has to tell us about.
    const QDir waiting(m_places.run + "/waiting"_L1);
    waiting.mkpath(u"."_s);
    QStringList wanted = needed;
    if (!m_prepared.isEmpty() && !wanted.contains(m_prepared)) {
        wanted << m_prepared;
    }
    for (const QString &name : waiting.entryList(QDir::Files | QDir::Hidden)) {
        if (!wanted.contains(name)) {
            QFile::remove(waiting.filePath(name));
        }
    }
    for (const QString &name : std::as_const(wanted)) {
        if (QFile marker(waiting.filePath(name)); ::Shares::isAccountName(name) && !marker.exists()) {
            (void)marker.open(QIODevice::WriteOnly);
        }
    }
}

void Sharing::applySecurity()
{
    QStringList wanted;
    for (const SharedFolder &share : std::as_const(m_shares)) {
        const QString boolean = booleanFor(seType(share.path));
        if (!boolean.isEmpty() && !wanted.contains(boolean)) {
            wanted << boolean;
        }
    }
    // Only until the next boot: this program starts with it, and does it again if it is still needed.
    for (const QString &boolean : std::as_const(m_booleans)) {
        if (!wanted.contains(boolean)) {
            run(u"setsebool"_s, {boolean, u"off"_s});
        }
    }
    QStringList ours;
    for (const QString &boolean : std::as_const(wanted)) {
        const QByteArray state = contents("/sys/fs/selinux/booleans/"_L1 + boolean);
        if (state.isEmpty()) { // there is no SELinux
            continue;
        }
        const bool isOn = state.startsWith('1');
        if (!isOn) {
            run(u"setsebool"_s, {boolean, u"on"_s});
        }
        if (!isOn || m_booleans.contains(boolean)) {
            ours << boolean;
        }
    }
    m_booleans = ours;
}

bool Sharing::applyServices(bool changed)
{
    const QString own = u"plasmacenter-sharing.service"_s;
    if (!m_shares.isEmpty()) {
        run(u"systemctl"_s, {u"--quiet"_s, u"--no-reload"_s, u"enable"_s, own});
        // wsdd shows this computer in the network of Windows; without it, it can still be opened by its name.
        const bool running = run(u"systemctl"_s, {u"--quiet"_s, u"start"_s, u"smb.service"_s});
        run(u"systemctl"_s, {u"--quiet"_s, u"start"_s, u"wsdd.service"_s});
        if (changed) {
            run(u"smbcontrol"_s, {u"smbd"_s, u"reload-config"_s});
        }
        return running;
    }
    if (changed) {
        run(u"systemctl"_s, {u"--quiet"_s, u"--no-reload"_s, u"disable"_s, own});
        if (isAlone()) {
            run(u"systemctl"_s, {u"--quiet"_s, u"stop"_s, u"wsdd.service"_s, u"smb.service"_s});
        } else {
            run(u"smbcontrol"_s, {u"smbd"_s, u"reload-config"_s});
        }
    }
    return true;
}

void Sharing::watchPasswords()
{
    for (const QString &file : {m_places.shadow, m_places.group}) {
        if (!m_watcher.files().contains(file)) {
            m_watcher.addPath(file);
        }
    }
}

QString Sharing::problem(const Person &person, const QString &path, const QString &name, const QMap<QString, QString> &access) const
{
    const QString canonical = openedBy(person, path);
    const QList<Person> people = m_people();
    QStringList homes;
    for (const Person &one : people) {
        homes << QFileInfo(one.home).canonicalFilePath();
    }
    homes.removeAll({});
    if (const QString refused = ::Shares::refusal(canonical, homes); !refused.isEmpty()) {
        return u"Folder."_s + refused;
    }
    if (const QString problem = ::Shares::nameProblem(name); !problem.isEmpty()) {
        return u"Name."_s + problem;
    }
    if (!::Shares::isAccountName(person.name) || !::Shares::isAccess(access)) {
        return u"Access"_s;
    }
    const QMap<QString, QStringList> groups = groupMembers(people);
    for (const QString &key : access.keys()) {
        if (key != ::Shares::s_everyone && (::Shares::isGroup(key) ? !groups.contains(key.sliced(1)) : !Accounts::find(people, key))) {
            return u"Access"_s;
        }
    }

    const auto isThis = [&](const SharedFolder &share) {
        return share.owner == person.name && share.path == canonical;
    };
    if (std::ranges::any_of(m_shares, [&](const SharedFolder &share) {
            return !isThis(share) && share.name.compare(name, Qt::CaseInsensitive) == 0;
        })) {
        return u"Name.taken"_s;
    }
    // One that somebody wrote in the configuration of Samba by hand.
    if (std::ranges::none_of(m_shares, isThis) && run(u"testparm"_s, {u"-s"_s, u"--section-name="_s + name, m_places.samba + "/smb.conf"_L1})) {
        return u"Name.taken"_s;
    }
    return {};
}

QString Sharing::share(const Person &person, const QString &path, const QString &name, const QMap<QString, QString> &access)
{
    if (const QString wrong = problem(person, path, name, access); !wrong.isEmpty()) {
        return wrong;
    }
    const QString canonical = openedBy(person, path);
    const auto isThis = [&](const SharedFolder &share) {
        return share.owner == person.name && share.path == canonical;
    };
    if (m_shares.isEmpty()) {
        m_sambaWasInUse =
            run(u"systemctl"_s, {u"--quiet"_s, u"is-active"_s, u"smb.service"_s}) || run(u"systemctl"_s, {u"--quiet"_s, u"is-enabled"_s, u"smb.service"_s});
        for (const Network &network : m_connected()) {
            if (!network.id.isEmpty()) {
                m_networks[network.id] = {network.name, network.cable, network.router};
            }
        }
    }
    const auto old = std::ranges::find_if(m_shares, isThis);
    SharedFolder share{name, canonical, person.name, access};
    share.access.remove(person.name);
    if (old == m_shares.end()) {
        m_shares << share;
    } else {
        // Whoever is inside with the access that is being taken away has to enter again.
        const QString before = old->name;
        *old = share;
        apply();
        run(u"smbcontrol"_s, {u"smbd"_s, u"close-share"_s, before});
    }
    const bool running = apply();

    if (m_prepared == person.name && !m_held.isEmpty()) {
        setPassword(person, m_held);
    }
    dropPrepared();
    Q_EMIT Changed();
    return running ? QString() : u"Samba"_s;
}

QString Sharing::unshare(const Person &person, const QString &path)
{
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const auto found = std::ranges::find_if(m_shares, [&](const SharedFolder &share) {
        return share.owner == person.name && (share.path == path || share.path == canonical);
    });
    if (found == m_shares.end()) {
        return u"Folder.missing"_s;
    }
    const QString name = found->name;
    m_shares.erase(found);
    apply();
    run(u"smbcontrol"_s, {u"smbd"_s, u"close-share"_s, name});
    if (m_shares.isEmpty()) {
        m_networks.clear();
        save();
    }
    Q_EMIT Changed();
    return {};
}

QString Sharing::allowNetwork(const QString &id, bool allowed)
{
    if (id.isEmpty()) {
        return u"Router"_s;
    }
    if (allowed) {
        const QList<Network> networks = m_connected();
        const auto network = std::ranges::find(networks, id, &Network::id);
        if (network == networks.end()) {
            return u"Network"_s;
        }
        m_networks[id] = {network->name, network->cable, network->router};
    } else {
        m_networks.remove(id);
    }
    save();
    applyNetworks();
    Q_EMIT Changed();
    return {};
}

QJsonArray Sharing::networks(bool all) const
{
    QJsonArray list;
    const auto add = [&list](const QString &id, const auto &network, bool connected, bool allowed) {
        list << QJsonObject{{u"id"_s, id},
                            {u"name"_s, network.name},
                            {u"cable"_s, network.cable},
                            {u"router"_s, network.router},
                            {u"connected"_s, connected},
                            {u"allowed"_s, allowed}};
    };
    const QList<Network> connected = m_connected();
    for (const Network &network : connected) {
        add(network.id, network, true, m_networks.contains(network.id));
    }
    for (const auto &[id, network] : m_networks.asKeyValueRange()) {
        const bool isConnected = std::ranges::find(connected, id, &Network::id) != connected.end();
        if (all && !isConnected) {
            add(id, network, false, true);
        }
    }
    return list;
}

QByteArray Sharing::info(const Person &person, const QString &path) const
{
    const QString canonical = openedBy(person, path);
    const QList<Person> all = m_people();
    QJsonArray people;
    QStringList homes;
    for (const Person &one : all) {
        homes << QFileInfo(one.home).canonicalFilePath();
        const QString state = !one.hasPassword() ? u"nopassword"_s : m_accounts.value(one.name).fingerprint == one.fingerprint() ? u"ready"_s : u"waiting"_s;
        people << QJsonObject{{u"name"_s, one.name}, {u"fullName"_s, one.fullName}, {u"me"_s, one.uid == person.uid}, {u"state"_s, state}};
    }
    homes.removeAll({});
    QJsonArray groups;
    for (const Group &group : m_groups(all)) {
        const bool isUsed = std::ranges::any_of(m_shares, [&](const SharedFolder &one) {
            return one.owner == person.name && one.path == canonical && one.access.contains(u'@' + group.name);
        });
        if (group.isOfPeople() || isUsed) {
            groups << QJsonObject{{u"name"_s, group.name}, {u"members"_s, QJsonArray::fromStringList(group.members)}};
        }
    }
    QStringList taken;
    QJsonObject share;
    for (const SharedFolder &one : m_shares) {
        taken << one.name;
        if (one.owner == person.name && one.path == canonical) {
            share = ::Shares::toJson({one}).first().toObject();
        }
    }
    const QString suggested = ::Shares::suggestedName(canonical, taken);
    return QJsonDocument(QJsonObject{{u"path"_s, canonical},
                                     {u"refusal"_s, ::Shares::refusal(canonical, homes)},
                                     {u"share"_s, share},
                                     {u"suggestedName"_s, suggested},
                                     {u"people"_s, people},
                                     {u"groups"_s, groups},
                                     {u"networks"_s, networks(false)},
                                     {u"computer"_s, QHostInfo::localHostName().section(u'.', 0, 0)}})
        .toJson(QJsonDocument::Compact);
}

QByteArray Sharing::list(const std::optional<Person> &person) const
{
    QList<SharedFolder> theirs = m_shares;
    theirs.removeIf([&person](const SharedFolder &share) {
        return person && share.owner != person->name;
    });
    return QJsonDocument(::Shares::toJson(theirs)).toJson(QJsonDocument::Compact);
}

QByteArray Sharing::sessions(const std::optional<Person> &person) const
{
    QByteArray output;
    if (m_shares.isEmpty() || !run(u"smbstatus"_s, {u"--json"_s}, &output)) {
        return "[]";
    }
    const QJsonObject status = QJsonDocument::fromJson(output).object();
    const QJsonObject sessions = status[u"sessions"_s].toObject();
    QJsonArray list;
    for (const QJsonValue &open : status[u"tcons"_s].toObject()) {
        const auto share = std::ranges::find_if(m_shares, [&](const SharedFolder &one) {
            return one.name.compare(open[u"service"_s].toString(), Qt::CaseInsensitive) == 0;
        });
        if (share == m_shares.end() || (person && share->owner != person->name)) {
            continue;
        }
        const QJsonValue session = sessions[open[u"session_id"_s].toString()];
        list << QJsonObject{{u"share"_s, share->name},
                            {u"user"_s, session[u"username"_s]},
                            {u"computer"_s, open[u"machine"_s]},
                            {u"since"_s, open[u"connected_at"_s]}};
    }
    return QJsonDocument(list).toJson(QJsonDocument::Compact);
}

QByteArray Sharing::status() const
{
    const auto isActive = [this](const QString &unit) {
        return run(u"systemctl"_s, {u"--quiet"_s, u"is-active"_s, unit});
    };
    return QJsonDocument(QJsonObject{{u"shares"_s, m_shares.size()},
                                     {u"samba"_s, isActive(u"smb.service"_s)},
                                     {u"discovery"_s, isActive(u"wsdd.service"_s)},
                                     {u"firewall"_s, isActive(u"firewalld.service"_s)},
                                     {u"networks"_s, networks(true)},
                                     {u"computer"_s, QHostInfo::localHostName().section(u'.', 0, 0)}})
        .toJson(QJsonDocument::Compact);
}

void Sharing::prepare(const Person &person)
{
    if (m_prepared != person.name) {
        dropPrepared();
        m_prepared = person.name;
        applyAccounts(m_people());
    }
    m_preparedEnds.start();
}

void Sharing::dropPrepared()
{
    wipe(m_held);
    m_prepared.clear();
    m_preparedEnds.stop();
}

void Sharing::setPassword(const Person &person, const QByteArray &password)
{
    Account &account = m_accounts[person.name];
    if (account.fingerprint != person.fingerprint() && m_samba.set(person.name, password)) {
        account.fingerprint = person.fingerprint();
        save();
        Q_EMIT Changed();
    }
}

void Sharing::receive(uint uid, const QString &account, QByteArray password)
{
    const bool needed = m_accounts.contains(account);
    if (needed || account == m_prepared) {
        const QList<Person> people = m_people();
        const Person *person = Accounts::find(people, account);
        // The lock screen runs as the person; everything else, as root. Checking it is slow on purpose: not if it is already known.
        if (person && (uid == 0 || uid == person->uid) && (!needed || m_accounts[account].fingerprint != person->fingerprint()) && person->isRight(password)) {
            if (needed) {
                setPassword(*person, password);
            } else {
                wipe(m_held);
                m_held = QByteArray(password.constData(), password.size());
            }
        }
    }
    wipe(password);
}

void Sharing::listen()
{
    QDir().mkpath(m_places.run);
    const QString path = m_places.run + "/password"_L1;
    QLocalServer::removeServer(path);
    m_server.setSocketOptions(QLocalServer::WorldAccessOption);
    m_server.setMaxPendingConnections(8);
    if (!m_server.listen(path)) {
        qWarning() << "Nobody will be able to tell us the passwords:" << m_server.errorString();
        return;
    }
    connect(&m_server, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *socket = m_server.nextPendingConnection()) {
            ucred peer{};
            socklen_t size = sizeof(peer);
            if (getsockopt(int(socket->socketDescriptor()), SOL_SOCKET, SO_PEERCRED, &peer, &size) != 0) {
                socket->deleteLater();
                continue;
            }
            socket->setReadBufferSize(1024);
            connect(socket, &QLocalSocket::disconnected, this, [this, socket, uid = peer.uid] {
                read(socket, uid);
            });
            QTimer::singleShot(3000, socket, &QObject::deleteLater);
            if (socket->state() == QLocalSocket::UnconnectedState) {
                read(socket, peer.uid);
            }
        }
    });
}

void Sharing::read(QLocalSocket *socket, uint uid)
{
    QByteArray message = socket->readAll();
    socket->deleteLater();
    const qsizetype middle = message.indexOf('\0');
    if (middle > 0 && message.endsWith('\0') && message.indexOf('\0', middle + 1) == message.size() - 1) {
        QByteArray password(message.constData() + middle + 1, message.size() - middle - 2);
        receive(uid, QString::fromLocal8Bit(message.constData()), password);
        wipe(password);
    }
    wipe(message);
}

std::optional<Person> Sharing::caller()
{
    const uint uid = connection().interface()->serviceUid(message().service());
    const QList<Person> people = m_people();
    if (const Person *person = Accounts::find(people, uid)) {
        return *person;
    }
    sendErrorReply(u"org.plasmacenter.Sharing.Error.Caller"_s, u"Only the people of this computer can share folders"_s);
    return {};
}

std::optional<Person> Sharing::callerOrRoot(bool *valid)
{
    *valid = connection().interface()->serviceUid(message().service()) == 0U;
    if (*valid) {
        return {};
    }
    const auto person = caller();
    *valid = person.has_value();
    return person;
}

void Sharing::answer(const QDBusMessage &call, const QString &error)
{
    const auto bus = QDBusConnection::systemBus();
    bus.send(error.isEmpty() ? call.createReply() : call.createErrorReply("org.plasmacenter.Sharing.Error."_L1 + error, error));
}

void Sharing::withPermission(const std::function<QString()> &action)
{
    setDelayedReply(true);
    const QDBusMessage call = message();
    auto question = QDBusMessage::createMethodCall(u"org.freedesktop.PolicyKit1"_s,
                                                   u"/org/freedesktop/PolicyKit1/Authority"_s,
                                                   u"org.freedesktop.PolicyKit1.Authority"_s,
                                                   u"CheckAuthorization"_s);
    question << QVariant::fromValue(Subject{u"system-bus-name"_s, {{u"name"_s, call.service()}}}) << u"org.plasmacenter.sharing.share"_s
             << QVariant::fromValue(QMap<QString, QString>()) << 1U /* it may ask */ << QString();
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(question, 5 * 60 * 1000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, call, action, watcher] {
        watcher->deleteLater();
        bool allowed = false;
        if (const QDBusMessage reply = watcher->reply(); reply.type() == QDBusMessage::ReplyMessage) {
            const auto result = reply.arguments().value(0).value<QDBusArgument>();
            result.beginStructure();
            result >> allowed;
        }
        answer(call, allowed ? action() : u"Denied"_s);
    });
}

QString Sharing::Info(const QString &path)
{
    const auto person = caller();
    return person ? QString::fromUtf8(info(*person, path)) : QString();
}

QString Sharing::Shares()
{
    bool valid = false;
    const auto person = callerOrRoot(&valid);
    return valid ? QString::fromUtf8(list(person)) : QString();
}

QString Sharing::Sessions()
{
    bool valid = false;
    const auto person = callerOrRoot(&valid);
    return valid ? QString::fromUtf8(sessions(person)) : QString();
}

QString Sharing::Status()
{
    bool valid = false;
    callerOrRoot(&valid);
    return valid ? QString::fromUtf8(status()) : QString();
}

void Sharing::Reload()
{
    bool valid = false;
    callerOrRoot(&valid);
    if (valid) {
        // Nothing new is allowed: it only repeats what already was.
        const bool running = apply();
        run(u"smbcontrol"_s, {u"smbd"_s, u"reload-config"_s});
        Q_EMIT Changed();
        if (!running) {
            sendErrorReply(u"org.plasmacenter.Sharing.Error.Samba"_s, u"Samba"_s);
        }
    }
}

void Sharing::Prepare()
{
    if (const auto person = caller()) {
        prepare(*person);
    }
}

void Sharing::Share(const QString &path, const QString &name, const QMap<QString, QString> &access)
{
    if (const auto person = caller()) {
        // Not a password for something that cannot be done.
        if (const QString wrong = problem(*person, path, name, access); !wrong.isEmpty()) {
            sendErrorReply("org.plasmacenter.Sharing.Error."_L1 + wrong, wrong);
            return;
        }
        withPermission([=, this] {
            return share(*person, path, name, access);
        });
    }
}

void Sharing::Unshare(const QString &path)
{
    // Closing what is open needs no permission.
    if (const auto person = caller()) {
        if (const QString error = unshare(*person, path); !error.isEmpty()) {
            sendErrorReply("org.plasmacenter.Sharing.Error."_L1 + error, error);
        }
    }
}

void Sharing::AllowNetwork(const QString &id, bool allowed)
{
    const auto person = caller();
    if (!person) {
        return;
    }
    const auto action = [=, this] {
        return allowNetwork(id, allowed);
    };
    const bool shares = std::ranges::find(m_shares, person->name, &SharedFolder::owner) != m_shares.end();
    if (allowed || !shares) {
        withPermission(action);
    } else {
        action();
    }
}
