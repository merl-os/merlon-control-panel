#include "companions.h"

#include <KConfigGroup>
#include <KDesktopFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

bool Companions::opens(const QString &desktopFile, const QString &scheme)
{
    const QString file = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, desktopFile);
    return !file.isEmpty() && KDesktopFile(file).desktopGroup().readXdgListEntry("MimeType").contains("x-scheme-handler/"_L1 + scheme);
}

Store::Store(QObject *parent)
    : QObject(parent)
    , m_installed(Companions::opens(u"appstore.desktop"_s, u"appstore"_s))
{
}

QUrl Store::library() const
{
    return m_installed ? QUrl(u"appstore:library"_s) : QUrl();
}
