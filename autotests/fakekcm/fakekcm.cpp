#include <KPluginFactory>
#include <KQuickConfigModule>
#include <QCoreApplication>

/** Talks to the test through dynamic properties of the application object. */
class FakeKcm : public KQuickConfigModule
{
    Q_OBJECT
public:
    FakeKcm(QObject *parent, const KPluginMetaData &data)
        : KQuickConfigModule(parent, data)
    {
        setButtons(Apply | Default);
        setSupportsInstantApply(qApp->property("fake_instant").toBool());
        qApp->setProperty("fake_kcm", QVariant::fromValue<QObject *>(this));
    }

    void load() override
    {
        KQuickConfigModule::load();
        setNeedsSave(qApp->property("fake_dirtyOnLoad").toBool());
    }

    void save() override
    {
        qApp->setProperty("fake_saves", qApp->property("fake_saves").toInt() + 1);
        KQuickConfigModule::save();
    }
};

K_PLUGIN_CLASS_WITH_JSON(FakeKcm, "kcm_fake.json")
#include "fakekcm.moc"
