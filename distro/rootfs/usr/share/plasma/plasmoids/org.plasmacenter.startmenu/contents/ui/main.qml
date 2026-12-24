import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.private.kicker as Kicker

PlasmoidItem {
    id: root

    readonly property Kicker.RootModel rootModel: Kicker.RootModel {
        autoPopulate: false
        appletInterface: root
        appNameFormat: 0
        flat: true
        sorted: true
        showSeparators: false
        showTopLevelItems: true
        showAllApps: true
        showAllAppsCategorized: false
        showRecentApps: false
        showRecentDocs: false
        showPowerSession: false
        showFavoritesPlaceholder: false

        Component.onCompleted: {
            favoritesModel.initForClient("org.plasmacenter.startmenu.favorites.instance-" + Plasmoid.id);
            if (!Plasmoid.configuration.pinnedReady) {
                if (favoritesModel.count < 1) {
                    favoritesModel.portOldFavorites(Plasmoid.configuration.pinned);
                }
                Plasmoid.configuration.pinnedReady = true;
            }
        }
    }
    readonly property Kicker.RunnerModel runnerModel: Kicker.RunnerModel {
        appletInterface: root
        mergeResults: true
        favoritesModel: root.rootModel.favoritesModel
    }
    readonly property Kicker.RecentUsageModel recentModel: Kicker.RecentUsageModel {
        favoritesModel: root.rootModel.favoritesModel
    }

    Plasmoid.icon: Plasmoid.configuration.icon
    preferredRepresentation: compactRepresentation
    hideOnWindowDeactivate: true

    compactRepresentation: MouseArea {
        id: button

        readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical

        Layout.minimumWidth: vertical ? 0 : height + 4
        Layout.minimumHeight: vertical ? width + 4 : 0
        hoverEnabled: true
        activeFocusOnTab: true
        onClicked: root.expanded = !root.expanded
        Accessible.name: Plasmoid.title
        Accessible.role: Accessible.Button
        Keys.onSpacePressed: root.expanded = !root.expanded
        Keys.onReturnPressed: root.expanded = !root.expanded

        // The same highlight as the buttons of the task manager.
        KSvg.FrameSvgItem {
            anchors.fill: parent
            anchors.leftMargin: button.vertical ? 0 : 2
            anchors.rightMargin: anchors.leftMargin
            visible: button.containsMouse || root.expanded
            imagePath: "widgets/tasks"
            prefix: "hover"
        }
        Kirigami.Icon {
            anchors.centerIn: parent
            // As the applications next to it: the largest size of icon that fits, with some room.
            width: Math.min(parent.width, parent.height) - 8
            height: width
            source: Plasmoid.icon
            scale: button.pressed ? 0.85 : 1
            Behavior on scale {
                NumberAnimation {
                    duration: Kirigami.Units.shortDuration
                }
            }
        }
    }

    fullRepresentation: StartMenu {
        menu: root
    }
}
