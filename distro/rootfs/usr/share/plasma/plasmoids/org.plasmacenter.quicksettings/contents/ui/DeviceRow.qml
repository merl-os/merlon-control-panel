import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.private.bluetooth as PlasmaBt

/** A paired device of the list. It opens to connect it, or to disconnect it. */
T.AbstractButton {
    id: root

    required property var model

    readonly property bool active: model.Connected
    readonly property bool changing: model.Connecting || model.Disconnecting

    function toggle(): void {
        // Whoever shares the model, like the widget of Plasma, then knows that it is on its way.
        const states = PlasmaBt.SharedDevicesStateProxyModel;
        if (active) {
            states.registerDisconnectingCallForDeviceUbi(model.Device.disconnectFromDevice(), model.Ubi);
        } else {
            states.registerConnectingCallForDeviceUbi(model.Device.connectToDevice(), model.Ubi);
        }
        checked = false;
    }

    checkable: true
    padding: 10
    implicitHeight: topPadding + implicitContentHeight + bottomPadding
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: model.DeviceFullName
    Accessible.description: status.text
    Keys.onReturnPressed: click()

    background: Rectangle {
        radius: 4
        color: Qt.alpha(Kirigami.Theme.textColor, root.checked ? 0.07 : root.down ? 0.04 : root.hovered || root.visualFocus ? 0.06 : 0)
    }
    contentItem: ColumnLayout {
        spacing: 10

        RowLayout {
            spacing: 12

            Kirigami.Icon {
                implicitWidth: 20
                implicitHeight: 20
                roundToIconSize: false
                source: root.model.Icon.endsWith("-symbolic") ? root.model.Icon : root.model.Icon + "-symbolic"
                fallback: "network-bluetooth-symbolic"
                isMask: true
                color: Kirigami.Theme.textColor
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    text: root.model.DeviceFullName
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                }
                PlasmaComponents.Label {
                    id: status
                    Layout.fillWidth: true
                    text: {
                        if (root.model.Connecting) {
                            return i18nc("@info:status device", "Connecting…");
                        }
                        if (root.model.Disconnecting) {
                            return i18nc("@info:status device", "Disconnecting…");
                        }
                        if (root.active) {
                            const battery = root.model.Battery;
                            return battery ? i18nc("@info:status device", "Connected, battery at %1%", battery.percentage) : i18nc("@info:status device", "Connected");
                        }
                        return root.model.ConnectionFailed ? i18nc("@info:status device", "Could not connect. Is it on and nearby?") : i18nc("@info:status device", "Paired");
                    }
                    textFormat: Text.PlainText
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                    elide: Text.ElideRight
                }
            }
        }
        TextButton {
            Layout.alignment: Qt.AlignRight
            Layout.minimumWidth: 140
            visible: root.checked
            enabled: !root.changing
            opacity: enabled ? 1 : 0.5
            primary: !root.active
            text: root.active ? i18nc("@action:button device", "Disconnect") : i18nc("@action:button device", "Connect")
            onClicked: root.toggle()
        }
    }
}
