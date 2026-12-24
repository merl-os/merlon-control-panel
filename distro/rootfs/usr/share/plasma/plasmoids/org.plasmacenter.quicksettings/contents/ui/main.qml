import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.networkmanagement as PlasmaNM
import org.kde.plasma.plasmoid
import org.kde.plasma.private.battery as Battery
import org.kde.plasma.private.volume as Volume

/** Network, sound and battery as a single button of the taskbar, which opens the usual settings. */
PlasmoidItem {
    id: root

    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical

    readonly property var sink: Volume.PreferredDevice.sink
    /** What PulseAudio calls 100 %. */
    readonly property int fullVolume: 65536
    readonly property int volume: sink ? Math.round(sink.volume / fullVolume * 100) : 0
    readonly property string volumeIcon: sink ? Volume.AudioIcon.forVolume(volume, sink.muted, "") : "audio-volume-muted"

    readonly property alias network: connection
    readonly property alias networkStatus: status
    readonly property alias battery: battery
    readonly property string batteryIcon: {
        const level = String(Math.round(battery.percent / 10) * 10).padStart(3, "0");
        return `battery-${level}${battery.pluggedIn ? "-charging" : ""}`;
    }

    function symbolic(icon: string): string {
        return icon.endsWith("-symbolic") ? icon : icon + "-symbolic";
    }

    PlasmaNM.ConnectionIcon {
        id: connection
        connectivity: status.connectivity
    }
    PlasmaNM.NetworkStatus {
        id: status
    }
    Battery.BatteryControlModel {
        id: battery
    }
    SettingsLauncher {
        id: launcher
    }

    toolTipMainText: status.activeConnections || i18nc("@info:tooltip", "No connection")
    toolTipSubText: {
        const lines = [];
        if (sink) {
            lines.push(sink.muted ? i18nc("@info:tooltip", "Sound is muted") : i18nc("@info:tooltip", "Volume: %1%", volume));
        }
        if (battery.hasInternalBatteries) {
            lines.push(battery.pluggedIn ? i18nc("@info:tooltip", "Battery: %1%, plugged in", battery.percent) : i18nc("@info:tooltip", "Battery: %1%", battery.percent));
        }
        return lines.join("\n");
    }
    switchWidth: Kirigami.Units.gridUnit * 12
    switchHeight: Kirigami.Units.gridUnit * 10

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Network Settings…")
            icon.name: "preferences-system-network"
            onTriggered: launcher.open("kcm_networkmanagement")
        },
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Sound Settings…")
            icon.name: "preferences-desktop-sound"
            onTriggered: launcher.open("kcm_pulseaudio")
        }
    ]

    compactRepresentation: MouseArea {
        id: button

        property int rotated: 0

        Layout.minimumWidth: root.vertical ? 0 : icons.implicitWidth + 16
        Layout.maximumWidth: root.vertical ? Infinity : Layout.minimumWidth
        Layout.minimumHeight: root.vertical ? icons.implicitHeight + 16 : 0
        hoverEnabled: true
        activeFocusOnTab: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: mouse => {
            if (mouse.button === Qt.LeftButton) {
                root.expanded = !root.expanded;
            } else if (root.sink) {
                root.sink.muted = !root.sink.muted;
            }
        }
        onWheel: wheel => {
            rotated += (wheel.inverted ? -1 : 1) * wheel.angleDelta.y;
            for (; rotated >= 120; rotated -= 120) {
                Volume.GlobalService.volumeUp();
            }
            for (; rotated <= -120; rotated += 120) {
                Volume.GlobalService.volumeDown();
            }
        }
        Accessible.name: Plasmoid.title
        Accessible.description: `${root.toolTipMainText}\n${root.toolTipSubText}`
        Accessible.role: Accessible.Button
        Keys.onSpacePressed: root.expanded = !root.expanded
        Keys.onReturnPressed: root.expanded = !root.expanded

        // The same highlight as the buttons of the task manager.
        KSvg.FrameSvgItem {
            anchors.fill: parent
            visible: button.containsMouse || root.expanded
            imagePath: "widgets/tasks"
            prefix: "hover"
        }
        GridLayout {
            id: icons
            anchors.centerIn: parent
            flow: root.vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
            columnSpacing: 8
            rowSpacing: 8

            Repeater {
                model: [connection.connectionIcon || "network-wired-unavailable", root.volumeIcon].concat(battery.hasInternalBatteries ? [root.batteryIcon] : [])

                Kirigami.Icon {
                    required property string modelData

                    // As the icons of the tray. The drawing fills four fifths.
                    implicitWidth: Plasmoid.configuration.iconSize
                    implicitHeight: Plasmoid.configuration.iconSize
                    roundToIconSize: false
                    source: root.symbolic(modelData)
                    isMask: true
                    color: Kirigami.Theme.textColor
                }
            }
        }
    }

    fullRepresentation: QuickSettings {
        widget: root
        settings: launcher
    }
}
