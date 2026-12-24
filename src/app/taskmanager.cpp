#include "taskmanager.h"

#include <KConfigGroup>
#include <KDesktopFile>
#include <QHash>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace
{
/** Whether there is something that opens its addresses, whoever has installed it. */
bool isInstalled()
{
    const QString file = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, u"taskmanager.desktop"_s);
    return !file.isEmpty() && KDesktopFile(file).desktopGroup().readXdgListEntry("MimeType").contains("x-scheme-handler/taskmanager"_L1);
}
}

TaskManager::TaskManager(QObject *parent)
    : QObject(parent)
    , m_installed(isInstalled())
{
}

QUrl TaskManager::home() const
{
    return m_installed ? QUrl(u"taskmanager:processes"_s) : QUrl();
}

QUrl TaskManager::about(const QString &module) const
{
    static const QHash<QString, QString> pages{
        {u"kcm_cpu"_s, u"performance/cpu"_s},
        {u"kcm_memory"_s, u"performance/memory"_s},
        {u"kcm_disks"_s, u"performance/disk"_s},
        {u"kcm_block_devices"_s, u"performance/disk"_s},
        {u"kcm_network"_s, u"performance/network"_s},
        {u"kcm_networkmanagement"_s, u"performance/network"_s},
        {u"kcm_vulkan"_s, u"performance/gpu"_s},
        {u"kcm_egl"_s, u"performance/gpu"_s},
        {u"kcm_glx"_s, u"performance/gpu"_s},
        {u"kcm_opencl"_s, u"performance/gpu"_s},
        {u"kcm_vaapi"_s, u"performance/gpu"_s},
        {u"kcm_autostart"_s, u"startup"_s},
        {u"kcm_users"_s, u"users"_s},
    };
    const QString page = pages.value(module);
    return m_installed && !page.isEmpty() ? QUrl(u"taskmanager:"_s + page) : QUrl();
}
