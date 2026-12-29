#pragma once

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>

#include <functional>

/** Runs a program of the system and says whether it ended well. @p input is what it reads, and @p output, what it writes. */
using Runner = std::function<bool(const QString &program, const QStringList &arguments, const QByteArray &input, QByteArray *output)>;

/** Someone who can sign in to this computer. */
struct Person {
    QString name;
    QString fullName;
    uint uid = 0;
    uint gid = 0; ///< of its main group
    QString home;
    QByteArray hash; ///< of the password, as in /etc/shadow

    bool hasPassword() const;
    bool isRight(const QByteArray &password) const;
    /** Tells one password from another one, without being of use to find it out. */
    QString fingerprint() const;
};

/** Several people who are given access at once. */
struct Group {
    QString name;
    uint gid = 0;
    QStringList members; ///< also those who have it as their main one

    /** Neither those of the system nor the one that each account has for itself. */
    bool isOfPeople() const;
};

namespace Accounts
{
/** The people of this computer: neither the accounts of the services nor those that are locked. */
QList<Person> people();
QList<Group> groups(const QList<Person> &people);
const Person *find(const QList<Person> &people, const QString &name);
const Person *find(const QList<Person> &people, uint uid);
}

/**
 * While it exists, the files are looked at with the permissions of a person, and not with those of root: nobody can share, or
 * find out that it exists, what they cannot open.
 */
class As
{
public:
    explicit As(const Person &person);
    ~As();
    Q_DISABLE_COPY_MOVE(As)

private:
    QList<uint> m_groups;
};

/** The passwords of Samba. It keeps them in a format of its own, which only the right password can give. */
class SambaPasswords
{
public:
    explicit SambaPasswords(Runner run);

    bool exists(const QString &account) const;
    /** Leaves the account with this password, and able to enter. */
    bool set(const QString &account, const QByteArray &password) const;
    /** It cannot enter until set() is called. */
    bool disable(const QString &account) const;
    bool remove(const QString &account) const;

private:
    Runner m_run;
};

void wipe(QByteArray &secret);
