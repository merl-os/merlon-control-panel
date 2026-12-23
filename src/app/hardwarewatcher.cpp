#include "hardwarewatcher.h"

#include "modulecatalog.h"

#include <KCModuleData>
#include <KPluginFactory>
#include <QTimer>

using namespace Qt::StringLiterals;

HardwareWatcher::HardwareWatcher(ModuleCatalog *catalog, QObject *parent)
    : QObject(parent)
    , m_catalog(catalog)
    // The modules of Plasma 6.8 that use KCModuleData::setRelevant(). Asking all of them would
    // mean loading a hundred libraries.
    , m_pending{u"kcm_touchpad"_s,
                u"kcm_touchscreen"_s,
                u"kcm_kwintouchscreen"_s,
                u"kcm_tablet"_s,
                u"kcm_gamecontroller"_s,
                u"kcm_bolt"_s,
                u"kcm_mouse"_s,
                u"kcm_audiocd"_s,
                u"kcm_cddb"_s,
                u"kcm_plasmalogin"_s}
{
    QTimer::singleShot(0, this, &HardwareWatcher::askNext);
}

void HardwareWatcher::askNext()
{
    if (m_pending.isEmpty()) {
        return;
    }
    const QString id = m_pending.takeFirst();
    if (const Module *module = m_catalog->find(id)) {
        const auto factory = KPluginFactory::loadFactory(module->metaData);
        if (KCModuleData *data = factory ? factory.plugin->create<KCModuleData>(this) : nullptr) {
            m_catalog->setRelevant(id, data->isRelevant());
            connect(data, &KCModuleData::relevantChanged, m_catalog, [this, id](bool relevant) {
                m_catalog->setRelevant(id, relevant);
            });
        }
    }
    // Back to the event loop between one and the next, so that the window stays responsive.
    QTimer::singleShot(0, this, &HardwareWatcher::askNext);
}
