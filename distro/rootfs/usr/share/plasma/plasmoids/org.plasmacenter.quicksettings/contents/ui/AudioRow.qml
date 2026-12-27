import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/** Speakers, headphones or a microphone: a click, and it is the one in use. */
T.AbstractButton {
    id: root

    required property var model
    required property string fallbackIcon

    readonly property var device: model.PulseObject
    readonly property var port: device?.ports[device.activePortIndex] ?? null
    readonly property bool current: device?.default ?? false

    text: {
        const properties = device?.pulseProperties ?? {};
        const nick = properties["node.nick"] ?? "";
        // Some cards only say what kind of output it is.
        const vague = /^(multichannel|usb audio|analog|digital|audio)$/i.test(nick);
        return (vague ? properties["alsa.card_name"] : nick) || device?.description || device?.name || "";
    }
    icon.name: {
        const kind = `${device?.formFactor ?? ""} ${port?.name ?? ""}`;
        if (/headset/i.test(kind)) {
            return "audio-headset-symbolic";
        }
        if (/headphone/i.test(kind) && fallbackIcon.includes("speakers")) {
            return "audio-headphones-symbolic";
        }
        return /hdmi|displayport/i.test(kind) ? "video-display-symbolic" : fallbackIcon;
    }

    // Less than in the other pages, which have a single list.
    padding: 6
    leftPadding: 10
    rightPadding: 10
    implicitHeight: topPadding + implicitContentHeight + bottomPadding
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: text
    Accessible.role: Accessible.RadioButton
    Accessible.checked: current
    Keys.onReturnPressed: click()
    onClicked: device.default = true

    background: Rectangle {
        radius: 4
        color: Qt.alpha(Kirigami.Theme.textColor, root.current ? 0.07 : root.down ? 0.04 : root.hovered || root.visualFocus ? 0.06 : 0)

        // As in the lists of Windows, a line next to the one in use.
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.current
            width: 3
            height: 16
            radius: 2
            color: Kirigami.Theme.highlightColor
        }
    }
    contentItem: RowLayout {
        spacing: 12

        Kirigami.Icon {
            implicitWidth: 20
            implicitHeight: 20
            roundToIconSize: false
            source: root.icon.name
            fallback: root.fallbackIcon
            isMask: true
            color: Kirigami.Theme.textColor
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: root.text
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }
            PlasmaComponents.Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: root.port?.description ?? ""
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                opacity: 0.7
                elide: Text.ElideRight
            }
        }
        Kirigami.Icon {
            visible: root.current
            implicitWidth: 16
            implicitHeight: 16
            source: "checkmark-symbolic"
            isMask: true
            color: Kirigami.Theme.textColor
        }
    }
}
