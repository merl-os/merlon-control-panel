#include "accounts.h"

#include <QCryptographicHash>

#include <algorithm>
#include <crypt.h>
#include <grp.h>
#include <memory>
#include <pwd.h>
#include <shadow.h>
#include <string.h>
#include <sys/fsuid.h>
#include <sys/syscall.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

void wipe(QByteArray &secret)
{
    if (!secret.isEmpty()) {
        explicit_bzero(secret.data(), size_t(secret.size()));
    }
    secret.clear();
}

bool Person::hasPassword() const
{
    return !hash.isEmpty();
}

bool Person::isRight(const QByteArray &password) const
{
    if (!hasPassword() || password.isEmpty()) {
        return false;
    }
    const auto data = std::make_unique<crypt_data>();
    memset(data.get(), 0, sizeof(crypt_data));
    const char *result = crypt_r(password.constData(), hash.constData(), data.get());
    const bool right = result && result[0] != '*' && hash == result;
    explicit_bzero(data.get(), sizeof(crypt_data));
    return right;
}

QString Person::fingerprint() const
{
    const QByteArray text = "plasmacenter-sharing:" + hash;
    return hasPassword() ? QString::fromLatin1(QCryptographicHash::hash(text, QCryptographicHash::Sha256).toHex()) : QString();
}

QList<Person> Accounts::people()
{
    QList<Person> list;
    setpwent();
    while (const passwd *entry = getpwent()) {
        const QByteArray shell(entry->pw_shell);
        if (entry->pw_uid < 1000 || entry->pw_uid >= 60000 || shell.endsWith("/nologin") || shell.endsWith("/false")) {
            continue;
        }
        Person person{QString::fromLocal8Bit(entry->pw_name),
                      QString::fromLocal8Bit(entry->pw_gecos).section(u',', 0, 0),
                      entry->pw_uid,
                      entry->pw_gid,
                      QString::fromLocal8Bit(entry->pw_dir),
                      {}};
        if (person.fullName.isEmpty()) {
            person.fullName = person.name;
        }
        if (const spwd *secret = getspnam(entry->pw_name)) {
            person.hash = secret->sp_pwdp;
        }
        if (!person.hash.startsWith('!') && !person.hash.startsWith('*')) {
            list << person;
        }
    }
    endpwent();
    return list;
}

bool Group::isOfPeople() const
{
    return gid >= 1000 && gid < 60000 && members != QStringList(name);
}

QList<Group> Accounts::groups(const QList<Person> &people)
{
    QList<Group> list;
    setgrent();
    while (const group *entry = getgrent()) {
        Group group{QString::fromLocal8Bit(entry->gr_name), entry->gr_gid, {}};
        for (const Person &person : people) {
            bool isIn = person.gid == entry->gr_gid;
            for (char **member = entry->gr_mem; *member && !isIn; ++member) {
                isIn = person.name == QString::fromLocal8Bit(*member);
            }
            if (isIn) {
                group.members << person.name;
            }
        }
        list << group;
    }
    endgrent();
    return list;
}

const Person *Accounts::find(const QList<Person> &people, const QString &name)
{
    const auto it = std::ranges::find(people, name, &Person::name);
    return it == people.end() ? nullptr : &*it;
}

const Person *Accounts::find(const QList<Person> &people, uint uid)
{
    const auto it = std::ranges::find(people, uid, &Person::uid);
    return it == people.end() ? nullptr : &*it;
}

// The functions of glibc would change it for the whole program, and D-Bus has its own thread.
As::As(const Person &person)
{
    if (geteuid() != 0) { // the tests
        return;
    }
    m_groups.resize(std::max(0, getgroups(0, nullptr)));
    m_groups.resize(std::max(0, getgroups(int(m_groups.size()), m_groups.data())));
    int count = 256;
    QList<gid_t> theirs(count);
    const QByteArray name = person.name.toLocal8Bit();
    if (getgrouplist(name.constData(), person.gid, theirs.data(), &count) < 0) {
        count = 0;
    }
    syscall(SYS_setgroups, count, theirs.constData());
    setfsgid(person.gid);
    setfsuid(person.uid);
}

As::~As()
{
    if (geteuid() == 0) {
        setfsuid(0);
        setfsgid(0);
        syscall(SYS_setgroups, m_groups.size(), m_groups.constData());
    }
}

SambaPasswords::SambaPasswords(Runner run)
    : m_run(std::move(run))
{
}

bool SambaPasswords::exists(const QString &account) const
{
    return m_run(u"pdbedit"_s, {u"-L"_s, u"-u"_s, account}, {}, nullptr);
}

bool SambaPasswords::set(const QString &account, const QByteArray &password) const
{
    QByteArray input = password + '\n' + password + '\n';
    const bool done = m_run(u"smbpasswd"_s, {u"-s"_s, u"-a"_s, account}, input, nullptr) && m_run(u"smbpasswd"_s, {u"-e"_s, account}, {}, nullptr);
    wipe(input);
    return done;
}

bool SambaPasswords::disable(const QString &account) const
{
    return m_run(u"smbpasswd"_s, {u"-d"_s, account}, {}, nullptr);
}

bool SambaPasswords::remove(const QString &account) const
{
    return m_run(u"smbpasswd"_s, {u"-x"_s, account}, {}, nullptr);
}
