#include "trayfilter.h"
#include "trayicons.h"
#include "traylist.h"

#include <KPluginFactory>
#include <KPluginMetaData>

#include <QFile>
#include <QtQml>

/**
 * The tray of Plasma with our own interface.
 *
 * Its menus, its clicks and its D-Bus service are in C++, inside a plugin that offers no other way
 * in. So we ask that plugin for the object, but as if it were called like us: Plasma then looks
 * for the QML and the settings under our name, and finds the ones in this library.
 *
 * Should a new version of Plasma lack the parts that we use, it is its own tray that is shown.
 */
class TrayFactory : public KPluginFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID KPluginFactory_iid FILE "metadata.json")
    Q_INTERFACES(KPluginFactory)

public:
    TrayFactory()
    {
        qmlRegisterType<TrayFilter>("org.plasmacenter.tray", 1, 0, "TrayFilter");
        qmlRegisterType<TrayList>("org.plasmacenter.tray", 1, 0, "TrayList");
        qmlRegisterSingletonType<TrayIcons>("org.plasmacenter.tray", 1, 0, "TrayIcons", [](QQmlEngine *, QJSEngine *) {
            return new TrayIcons;
        });
    }

protected:
    QObject *create(const char *, QWidget *, QObject *parent, const QVariantList &args) override
    {
        const KPluginMetaData original(QStringLiteral("plasma/applets/org.kde.plasma.systemtray"));
        const auto loaded = KPluginFactory::loadFactory(original);
        if (!loaded) {
            qWarning() << "The tray of Plasma cannot be loaded:" << loaded.errorString;
            return nullptr;
        }
        const QString parts = QStringLiteral(":/qt/qml/plasma/applet/org/kde/plasma/systemtray/");
        if (!QFile::exists(parts + u"SystemTrayState.qml") || !QFile::exists(parts + u"PlasmoidPopupsContainer.qml")) {
            qWarning() << "The tray of Plasma has changed: it is shown as it is.";
            return loaded.plugin->create<QObject>(parent, args);
        }
        loaded.plugin->setMetaData(metaData());
        QObject *tray = loaded.plugin->create<QObject>(parent, args);
        loaded.plugin->setMetaData(original);
        return tray;
    }
};

#include "plugin.moc"
