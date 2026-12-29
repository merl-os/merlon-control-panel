#pragma once

#include "accounts.h"
#include "network.h"
#include "shares.h"

#include <QDBusContext>
#include <QDBusMessage>
#include <QFileSystemWatcher>
#include <QLocalServer>
#include <QMap>
#include <QObject>
#include <QTimer>

#include <optional>

class QLocalSocket;

/** Where everything is. The tests have a folder of their own. */
struct Places {
    QString state = QStringLiteral("/var/lib/plasmacenter-sharing");
    QString run = QStringLiteral("/run/plasmacenter-sharing");
    QString samba = QStringLiteral("/etc/samba");
    QString shadow = QStringLiteral("/etc/shadow");
    QString group = QStringLiteral("/etc/group");
};

/**
 * Shares folders on behalf of the people of this computer: org.plasmacenter.Sharing in the system bus.
 *
 * m_shares is what they have asked for; apply() leaves the system as it says: the configuration of Samba,
 * its passwords, SELinux, the services and the firewall.
 */
class Sharing : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.plasmacenter.Sharing")

public:
    using People = std::function<QList<Person>()>;
    using Groups = std::function<QList<Group>(const QList<Person> &people)>;
    using Networks = std::function<QList<Network>()>;
    Sharing(const Places &places, Runner run, People people, Groups groups, Networks networks, QObject *parent = nullptr);

    /** Whether it has to stay, or can end until it is needed again. */
    bool isNeeded() const;
    /** Says whether Samba is running, if it has to. */
    bool apply();

    /** Why a folder cannot be shared like this; empty if it can. */
    QString problem(const Person &person, const QString &path, const QString &name, const QMap<QString, QString> &access) const;

    // What the calls do, once it is known who asks and that they may. They return the code of an error.
    QString share(const Person &person, const QString &path, const QString &name, const QMap<QString, QString> &access);
    QString unshare(const Person &person, const QString &path);
    QString allowNetwork(const QString &id, bool allowed);
    QByteArray info(const Person &person, const QString &path) const;
    /** @p person: whose, or nobody for those of everyone. */
    QByteArray list(const std::optional<Person> &person) const;
    QByteArray sessions(const std::optional<Person> &person) const;
    QByteArray status() const;
    void prepare(const Person &person);
    /** Somebody has typed a password, perhaps wrong. @p uid is that of the program that says so. */
    void receive(uint uid, const QString &account, QByteArray password);

    const QList<SharedFolder> &shares() const
    {
        return m_shares;
    }

public Q_SLOTS:
    /** Everything the window needs to know about a folder, in JSON. */
    Q_SCRIPTABLE QString Info(const QString &path);
    /** The caller is about to share something: if polkit asks for their password, it is the one that will be used. */
    Q_SCRIPTABLE void Prepare();
    /** The shared folders of the caller, or all of them for root, in JSON. */
    Q_SCRIPTABLE QString Shares();
    /** Who has them open now, in JSON. */
    Q_SCRIPTABLE QString Sessions();
    /** Whether everything they need is running, in JSON. */
    Q_SCRIPTABLE QString Status();
    /** Leaves the system again as it has to be, in case somebody has changed something by hand. */
    Q_SCRIPTABLE void Reload();
    /** @p access: account, "@group", or "*" for all → "read" or "write". */
    Q_SCRIPTABLE void Share(const QString &path, const QString &name, const QMap<QString, QString> &access);
    Q_SCRIPTABLE void Unshare(const QString &path);
    Q_SCRIPTABLE void AllowNetwork(const QString &id, bool allowed);

Q_SIGNALS:
    Q_SCRIPTABLE void Changed();

private:
    struct Account {
        QString fingerprint; ///< of the password that Samba has; empty if it has none that is any use
        bool adopted = false; ///< it was in Samba before
    };
    struct AllowedNetwork {
        QString name;
        bool cable = false;
        QString router;
    };

    bool isAlone() const;
    void load();
    void save() const;
    bool applyConfiguration();
    void applyAccounts(const QList<Person> &people);
    void applySecurity();
    bool applyServices(bool changed);
    void applyNetworks();
    /** Those that are connected, and also those that are only allowed if @p all. */
    QJsonArray networks(bool all) const;
    void watchPasswords();
    void listen();
    void read(QLocalSocket *socket, uint uid);
    void setPassword(const Person &person, const QByteArray &password);
    void dropPrepared();
    /** Who calls; answers with an error if it is nobody of this computer. */
    std::optional<Person> caller();
    /** Nobody if it is root, who sees those of everyone. */
    std::optional<Person> callerOrRoot(bool *valid);
    bool run(const QString &program, const QStringList &arguments, QByteArray *output = nullptr) const;
    QMap<QString, QStringList> groupMembers(const QList<Person> &people) const;
    void withPermission(const std::function<QString()> &action);
    void answer(const QDBusMessage &call, const QString &error);

    const Places m_places;
    const Runner m_run;
    const People m_people;
    const Groups m_groups;
    const Networks m_connected;
    const SambaPasswords m_samba;
    Firewall m_firewall;
    QLocalServer m_server;
    QFileSystemWatcher m_watcher;
    QTimer m_passwordsChanged;

    QList<SharedFolder> m_shares;
    QMap<QString, Account> m_accounts;
    QMap<QString, AllowedNetwork> m_networks; ///< by their id
    /** Samba was already in use when the first folder was shared: its configuration and its services are left alone. */
    bool m_sambaWasInUse = false;
    QStringList m_booleans; ///< of SELinux, that have been turned on here

    // Only while the window that shares a folder is open.
    QString m_prepared;
    QByteArray m_held;
    QTimer m_preparedEnds;
};
