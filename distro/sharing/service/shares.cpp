#include "shares.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace
{
bool isInside(const QString &path, const QString &folder)
{
    return path == folder || path.startsWith(folder.endsWith(u'/') ? folder : folder + u'/');
}

bool hasControl(const QString &text)
{
    return std::ranges::any_of(text, [](QChar c) {
        return c.category() == QChar::Other_Control || c == QChar::LineSeparator || c == QChar::ParagraphSeparator;
    });
}
}

QString Shares::refusal(const QString &path, const QStringList &homes)
{
    if (path.isEmpty() || !QFileInfo(path).isDir()) {
        return u"missing"_s;
    }
    // Samba replaces %u, takes the quotes away, joins the lines that end in a backslash and trims the spaces.
    static const QRegularExpression special(uR"([%"\\]|\s$)"_s);
    if (path.contains(special) || hasControl(path)) {
        return u"characters"_s;
    }
    for (const QString &home : homes) {
        if (isInside(home, path)) {
            return path == home ? u"home"_s : u"system"_s;
        }
        if (home != "/"_L1 && isInside(path, home)) {
            // Keys, passwords and programs that start with the session.
            return path.sliced(home.size()).contains("/."_L1) ? u"hidden"_s : QString();
        }
    }
    static const QStringList data{u"/home"_s, u"/var/home"_s, u"/mnt"_s, u"/var/mnt"_s, u"/media"_s, u"/run/media"_s, u"/srv"_s, u"/var/srv"_s};
    const bool isData = std::ranges::any_of(data, [&path](const QString &folder) {
        return path != folder && isInside(path, folder);
    });
    return isData ? QString() : u"system"_s;
}

QString Shares::nameProblem(const QString &name)
{
    if (name.trimmed().isEmpty()) {
        return u"empty"_s;
    }
    if (name.size() > 80) {
        return u"long"_s;
    }
    // Those that Samba does not take, those of its configuration, and a dollar, which would hide it.
    static const QRegularExpression special(uR"([%<>*?|/\\+=;:",\[\]#$])"_s);
    if (name.contains(special) || hasControl(name) || name != name.trimmed()) {
        return u"characters"_s;
    }
    static const QStringList reserved{u"global"_s, u"globals"_s, u"homes"_s, u"printers"_s, u"ipc"_s};
    return reserved.contains(name, Qt::CaseInsensitive) ? u"reserved"_s : QString();
}

QString Shares::suggestedName(const QString &path, const QStringList &taken)
{
    static const QRegularExpression special(uR"([%<>*?|/\\+=;:",\[\]#$[:cntrl:]])"_s);
    QString name = QFileInfo(path).fileName().remove(special).left(70).trimmed();
    if (!nameProblem(name).isEmpty()) {
        name = u"Folder"_s;
    }
    QString free = name;
    for (int i = 2; taken.contains(free, Qt::CaseInsensitive); ++i) {
        free = name + u' ' + QString::number(i);
    }
    return free;
}

bool Shares::isAccountName(const QString &name)
{
    static const QRegularExpression valid(u"^[A-Za-z0-9_][A-Za-z0-9_.-]{0,63}$"_s);
    // $ also matches before a final line break.
    return valid.match(name).hasMatch() && !name.endsWith(u'\n');
}

bool Shares::isGroup(const QString &key)
{
    return key.startsWith(u'@');
}

bool Shares::isAccess(const QMap<QString, QString> &access)
{
    return std::ranges::all_of(access.asKeyValueRange(), [](const auto &entry) {
        const QString &key = entry.first;
        return (key == s_everyone || isAccountName(isGroup(key) ? key.sliced(1) : key)) && (entry.second == "read"_L1 || entry.second == "write"_L1);
    });
}

QStringList Shares::accounts(const QList<SharedFolder> &shares, const QStringList &everyone, const QMap<QString, QStringList> &groups)
{
    QSet<QString> found;
    const auto add = [&found](const QStringList &names) {
        found.unite(QSet(names.begin(), names.end()));
    };
    for (const SharedFolder &share : shares) {
        found.insert(share.owner);
        for (const QString &key : share.access.keys()) {
            add(key == s_everyone ? everyone : isGroup(key) ? groups.value(key.sliced(1)) : QStringList(key));
        }
    }
    QStringList list(found.begin(), found.end());
    list.sort();
    return list;
}

QByteArray Shares::configuration(const QList<SharedFolder> &shares, bool alone)
{
    QString text = u"# Written by Merlon when a folder is shared from its menu: changes made here are lost.\n"_s;
    if (alone) {
        // Only for modern systems, which find this computer with WS-Discovery and mDNS instead of NetBIOS.
        // The homes and the printers of the example configuration would be shared as well.
        text +=
            uR"(
[global]
	workgroup = WORKGROUP
	disable netbios = yes
	smb ports = 445
	server min protocol = SMB2_10
	server signing = mandatory
	map to guest = Never
	load printers = no
	disable spoolss = yes

[homes]
	available = no

[printers]
	available = no

[print$]
	available = no
)"_s;
    }
    for (const SharedFolder &share : shares) {
        const bool everyone = share.access.contains(s_everyone);
        QStringList readers{share.owner};
        QStringList writers{share.owner};
        for (const auto &[key, access] : share.access.asKeyValueRange()) {
            if (key != s_everyone && key != share.owner) {
                // With a plus, a group of this computer; an at sign would look for it in the network first.
                const QString name = isGroup(key) ? u'+' + key.sliced(1) : key;
                readers << name;
                if (access == "write"_L1) {
                    writers << name;
                }
            }
        }
        const bool allWrite = share.access.value(s_everyone) == "write"_L1;
        text += u"\n[%1]\n"_s.arg(share.name);
        // Inside it is always who shares it: the permissions of the files do not have to change, and nobody reaches more than them.
        text += u"\tpath = "_s + share.path + u"\n\tforce user = "_s + share.owner + u'\n';
        text += u"\tguest ok = no\n\tbrowseable = yes\n\twide links = no\n\tcreate mask = 0644\n"_s;
        if (!everyone) {
            text += u"\tvalid users = "_s + readers.join(u' ') + u'\n';
        }
        text += allWrite ? u"\tread only = no\n"_s : u"\tread only = yes\n\twrite list = "_s + writers.join(u' ') + u'\n';
    }
    return text.toUtf8();
}

QByteArray Shares::withInclude(const QByteArray &smbConf, const QString &file)
{
    const QRegularExpression present(u"^\\s*include\\s*=\\s*%1\\s*$"_s.arg(QRegularExpression::escape(file)), QRegularExpression::MultilineOption);
    if (QString::fromUtf8(smbConf).contains(present)) {
        return smbConf;
    }
    QByteArray text = smbConf;
    if (!text.isEmpty() && !text.endsWith('\n')) {
        text += '\n';
    }
    return text + "\n# The folders that are shared from their menu.\n[global]\n\tinclude = " + file.toUtf8() + '\n';
}

QJsonArray Shares::toJson(const QList<SharedFolder> &shares)
{
    QJsonArray array;
    for (const SharedFolder &share : shares) {
        QJsonObject access;
        for (const auto &[account, what] : share.access.asKeyValueRange()) {
            access[account] = what;
        }
        array << QJsonObject{{u"name"_s, share.name}, {u"path"_s, share.path}, {u"owner"_s, share.owner}, {u"access"_s, access}};
    }
    return array;
}

QList<SharedFolder> Shares::fromJson(const QJsonArray &array)
{
    QList<SharedFolder> shares;
    for (const QJsonValue &value : array) {
        SharedFolder share{value[u"name"_s].toString(), value[u"path"_s].toString(), value[u"owner"_s].toString(), {}};
        const QJsonObject access = value[u"access"_s].toObject();
        for (auto it = access.begin(); it != access.end(); ++it) {
            share.access[it.key()] = it.value().toString();
        }
        if (nameProblem(share.name).isEmpty() && isAccountName(share.owner) && isAccess(share.access)) {
            shares << share;
        }
    }
    return shares;
}
