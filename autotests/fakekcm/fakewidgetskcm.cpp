#include <KCModule>
#include <KPluginFactory>
#include <QLabel>
#include <QVBoxLayout>

/** Builds its interface the way Plasma's QtWidgets modules do. */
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
    }
};

K_PLUGIN_CLASS_WITH_JSON(FakeWidgetsKcm, "kcm_fake.json")
#include "fakewidgetskcm.moc"
