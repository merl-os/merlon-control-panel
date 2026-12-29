#include <KAbstractFileItemActionPlugin>
#include <KFileItemListProperties>
#include <KLocalizedString>
#include <KPluginFactory>

#include <QAction>
#include <QIcon>
#include <QProcess>
#include <QWidget>

using namespace Qt::StringLiterals;

/** "Share on the Network…" in the menu of a folder. Everything else is in the window it opens. */
class SharingAction : public KAbstractFileItemActionPlugin
{
    Q_OBJECT

public:
    SharingAction(QObject *parent, const QVariantList &)
        : KAbstractFileItemActionPlugin(parent)
    {
    }

    QList<QAction *> actions(const KFileItemListProperties &items, QWidget *parentWidget) override
    {
        const QList<QUrl> urls = items.urlList();
        if (urls.size() != 1 || !items.isDirectory() || !items.isLocal() || !urls.first().isLocalFile()) {
            return {};
        }
        auto *action = new QAction(QIcon::fromTheme(u"folder-network"_s), i18nc("@action:inmenu", "Share on the Network…"), parentWidget);
        connect(action, &QAction::triggered, this, [path = urls.first().toLocalFile()] {
            QProcess::startDetached(u"plasmacenter-sharing"_s, {u"--"_s, path});
        });
        return {action};
    }
};

K_PLUGIN_CLASS_WITH_JSON(SharingAction, "sharingaction.json")

#include "sharingaction.moc"
