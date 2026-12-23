#include <KPluginFactory>
#include <KQuickConfigModule>

class FakePickyKcm : public KQuickConfigModule
{
    Q_OBJECT
public:
    FakePickyKcm(QObject *parent, const KPluginMetaData &data)
        : KQuickConfigModule(parent, data)
    {
    }
};

K_PLUGIN_CLASS_WITH_JSON(FakePickyKcm, "kcm_fakepicky.json")
#include "fakepickykcm.moc"
