import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.networkmanagement as PlasmaNM

/** A network of the list. It opens to connect, and asks for the password if it is a new one. */
T.AbstractButton {
    id: root

    required property var model
    required property var handler

    readonly property bool active: model.ConnectionState === PlasmaNM.Enums.Activated
    readonly property bool changing: model.ConnectionState === PlasmaNM.Enums.Activating || model.ConnectionState === PlasmaNM.Enums.Deactivating
    readonly property bool isNew: !model.Uuid
    /** Those of companies need more than a password: Plasma asks for it in a window of its own. */
    readonly property bool needsPassword: isNew && model.Type === PlasmaNM.Enums.Wireless
        && [PlasmaNM.Enums.StaticWep, PlasmaNM.Enums.WpaPsk, PlasmaNM.Enums.Wpa2Psk, PlasmaNM.Enums.SAE].includes(model.SecurityType)
    readonly property bool passwordIsValid: {
        const length = password.text.length;
        switch (model.SecurityType) {
        case PlasmaNM.Enums.StaticWep:
            return length > 0;
        case PlasmaNM.Enums.SAE:
            return length > 0;
        default:
            return length >= 8 && length <= 64;
        }
    }

    function toggle(): void {
        if (active || changing) {
            handler.deactivateConnection(model.ConnectionPath, model.DevicePath);
        } else if (!isNew) {
            handler.activateConnection(model.ConnectionPath, model.DevicePath, model.SpecificPath);
        } else if (!needsPassword) {
            handler.addAndActivateConnection(model.DevicePath, model.SpecificPath);
        } else if (passwordIsValid) {
            handler.addAndActivateConnection(model.DevicePath, model.SpecificPath, password.text);
            password.clear();
        } else {
            return;
        }
        checked = false;
    }

    checkable: true
    padding: 10
    implicitHeight: topPadding + implicitContentHeight + bottomPadding
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: model.ItemUniqueName
    Keys.onReturnPressed: click()
    onCheckedChanged: {
        if (checked && needsPassword) {
            password.forceActiveFocus();
        }
    }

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
                source: root.model.ConnectionIcon.endsWith("-symbolic") ? root.model.ConnectionIcon : root.model.ConnectionIcon + "-symbolic"
                fallback: "network-wired-symbolic"
                isMask: true
                color: Kirigami.Theme.textColor
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    text: root.model.ItemUniqueName
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                }
                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: {
                        if (root.active) {
                            return i18nc("@info:status network", "Connected");
                        }
                        if (root.changing) {
                            return root.model.ConnectionState === PlasmaNM.Enums.Activating ? i18nc("@info:status network", "Connecting…") : i18nc("@info:status network", "Disconnecting…");
                        }
                        return root.checked && !root.isNew ? i18nc("@info:status network", "Known network") : "";
                    }
                    textFormat: Text.PlainText
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                    elide: Text.ElideRight
                }
            }
        }
        PlasmaComponents.TextField {
            id: password
            Layout.fillWidth: true
            visible: root.checked && root.needsPassword && !root.active
            echoMode: TextInput.Password
            inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
            placeholderText: i18nc("@info:placeholder", "Password of the network")
            onAccepted: root.toggle()
        }
        TextButton {
            Layout.alignment: Qt.AlignRight
            Layout.minimumWidth: 140
            visible: root.checked
            enabled: root.active || root.changing || !root.needsPassword || root.passwordIsValid
            opacity: enabled ? 1 : 0.5
            primary: !root.active && !root.changing
            text: root.active ? i18nc("@action:button network", "Disconnect") : root.changing ? i18nc("@action:button", "Cancel") : i18nc("@action:button network", "Connect")
            onClicked: root.toggle()
        }
    }
}
