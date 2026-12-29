#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QString>

/** A folder that other computers can open. */
struct SharedFolder {
    QString name; ///< what they see
    QString path;
    QString owner; ///< who shares it: whatever is done inside is done as them
    QMap<QString, QString> access; ///< account, "@group", or "*" for all of them → "read" or "write"

    bool operator==(const SharedFolder &) const = default;
};

/** What is shared, and how it is told to Samba. No files are touched here. */
namespace Shares
{
inline constexpr QLatin1StringView s_everyone{"*"};

/** Why a folder cannot be shared: "missing", "home", "hidden", "system" or "characters". Empty if it can. */
QString refusal(const QString &canonicalPath, const QStringList &homes);

/** Why a name cannot be used: "empty", "long", "characters" or "reserved". Empty if it can. */
QString nameProblem(const QString &name);
/** A valid name for the folder, different from @p taken. */
QString suggestedName(const QString &path, const QStringList &taken);

/** Whether it can be written in the configuration of Samba as a name, without it meaning anything else. */
bool isAccountName(const QString &name);
/** Whether @p key of the access of a folder is a group. */
bool isGroup(const QString &key);
bool isAccess(const QMap<QString, QString> &access);

/** The accounts that need a password in Samba. @p groups: name → accounts in it. */
QStringList accounts(const QList<SharedFolder> &shares, const QStringList &everyone, const QMap<QString, QStringList> &groups);

/** The file that is included from smb.conf. With @p alone, Samba was not in use before and only has to serve this. */
QByteArray configuration(const QList<SharedFolder> &shares, bool alone);
/** @p smbConf with the line that includes @p file, or the same one if it already has it. */
QByteArray withInclude(const QByteArray &smbConf, const QString &file);

QJsonArray toJson(const QList<SharedFolder> &shares);
QList<SharedFolder> fromJson(const QJsonArray &array);
}
