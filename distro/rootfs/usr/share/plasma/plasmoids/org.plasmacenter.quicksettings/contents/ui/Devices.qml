import QtQuick
import QtQuick.Layouts
import org.kde.bluezqt as BluezQt
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.private.bluetooth as PlasmaBt

/** The Bluetooth devices that are already paired, to connect them, and the way to add another one. */
ColumnLayout {
    id: root

    /** It has just been switched on, which takes a moment. */
    required property bool starting
    readonly property bool on: BluezQt.Manager.bluetoothOperational

    signal closed
    signal settingsRequested
    signal switchOnRequested
    /** The window of Plasma to pair a device is open: it also knows about codes and confirmations. */
    signal pairingStarted

    spacing: 4

    RowLayout {
        Layout.fillWidth: true
        Layout.preferredHeight: 36
        spacing: 4

        FlatButton {
            icon.name: "go-previous-symbolic"
            text: i18nc("@action:button", "Back")
            onClicked: root.closed()
        }
        PlasmaComponents.Label {
            Layout.fillWidth: true
            text: i18nc("@title", "Bluetooth")
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
        }
    }
    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true

        PlasmaComponents.ScrollView {
            anchors.fill: parent
            visible: root.on
            PlasmaComponents.ScrollBar.horizontal.policy: PlasmaComponents.ScrollBar.AlwaysOff

            ListView {
                id: list
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: PlasmaBt.DevicesProxyModel {
                    hideBlockedDevices: true
                    // Not with a binding, which loops.
                    Component.onCompleted: sourceModel = PlasmaBt.SharedDevicesStateProxyModel
                }
                delegate: DeviceRow {
                    width: ListView.view.width
                }
            }
        }
        ColumnLayout {
            anchors.centerIn: parent
            width: parent.width - 48
            visible: !root.on || list.count === 0
            spacing: 12

            Kirigami.Icon {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: 32
                implicitHeight: 32
                source: root.on || root.starting ? "network-bluetooth-symbolic" : "network-bluetooth-inactive-symbolic"
                isMask: true
                color: Kirigami.Theme.textColor
                opacity: 0.7
            }
            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: {
                    if (root.on) {
                        return i18nc("@info", "There are no paired devices yet");
                    }
                    return root.starting ? i18nc("@info:status", "Switching Bluetooth on…") : i18nc("@info:status", "Bluetooth is off");
                }
                textFormat: Text.PlainText
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                opacity: 0.7
            }
            TextButton {
                Layout.alignment: Qt.AlignHCenter
                Layout.minimumWidth: 140
                visible: !root.on && !root.starting
                primary: true
                text: i18nc("@action:button", "Switch on")
                onClicked: root.switchOnRequested()
            }
        }
    }
    TextButton {
        Layout.fillWidth: true
        visible: root.on
        primary: true
        text: i18nc("@action:button", "Add device")
        onClicked: {
            PlasmaBt.LaunchApp.launchWizard();
            root.pairingStarted();
        }
    }
    TextButton {
        Layout.fillWidth: true
        text: i18nc("@action:button", "More Bluetooth settings")
        onClicked: root.settingsRequested()
    }
}
