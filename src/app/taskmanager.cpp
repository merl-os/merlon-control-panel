#include "taskmanager.h"

#include "companions.h"

#include <QHash>

using namespace Qt::StringLiterals;

TaskManager::TaskManager(QObject *parent)
    : QObject(parent)
    , m_installed(Companions::opens(u"taskmanager.desktop"_s, u"taskmanager"_s))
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
