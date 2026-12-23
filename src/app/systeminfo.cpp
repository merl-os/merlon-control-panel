#include "systeminfo.h"

#include <KOSRelease>
#include <KUser>
#include <QSysInfo>

QString SystemInfo::userName() const
{
    const KUser user;
    const QString fullName = user.property(KUser::FullName).toString();
    return fullName.isEmpty() ? user.loginName() : fullName;
}

QUrl SystemInfo::avatar() const
{
    const QString path = KUser().faceIconPath();
    return path.isEmpty() ? QUrl() : QUrl::fromLocalFile(path);
}

QString SystemInfo::hostName() const
{
    return QSysInfo::machineHostName();
}

QString SystemInfo::osName() const
{
    return KOSRelease().prettyName();
}

QString SystemInfo::osLogo() const
{
    const QString logo = KOSRelease().logo();
    return logo.isEmpty() ? QStringLiteral("computer") : logo;
}
