#include <KCModule>
#include <KPluginFactory>
#include <QCoreApplication>
#include <QLabel>
#include <QVBoxLayout>

/** Builds its interface the way Plasma's QtWidgets modules do. See FakeKcm for the properties. */
class FakeWidgetsKcm : public KCModule
{
    Q_OBJECT
public:
    FakeWidgetsKcm(QObject *parent, const KPluginMetaData &data)
        : KCModule(parent, data)
    {
        setButtons(Apply | Default);
        auto layout = new QVBoxLayout(widget());
        layout->addWidget(new QLabel(QStringLiteral("fake"), widget()));
        qApp->setProperty("fake_kcm", QVariant::fromValue<QObject *>(this));
    }

    void save() override
    {
        qApp->setProperty("fake_saves", qApp->property("fake_saves").toInt() + 1);
        KCModule::save();
    }
};

K_PLUGIN_CLASS_WITH_JSON(FakeWidgetsKcm, "kcm_fake.json")
#include "fakewidgetskcm.moc"
