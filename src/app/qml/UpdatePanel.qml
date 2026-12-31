import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** How up to date the computer is and what there is to install, as in Windows Update. */
ColumnLayout {
    id: root

    readonly property bool busy: Updates.state === Updates.Checking || Updates.state === Updates.Installing
    readonly property bool pending: Updates.items.length > 0
    readonly property bool firmware: Updates.optionalItems.some(item => item.current)

    FirmwareDialog {
        id: firmwareDialog
    }

    spacing: 4
    Component.onCompleted: Updates.checkOnce()

    RowLayout {
        Layout.fillWidth: true
        Layout.bottomMargin: 12
        spacing: 20

        Item {
            implicitWidth: 64
            implicitHeight: 64

            Glyph {
                id: arrows
                anchors.fill: parent
                name: "system-software-update"

                RotationAnimation on rotation {
                    running: root.busy && Kirigami.Units.longDuration > 0
                    from: 0
                    to: 360
                    duration: 2400
                    loops: Animation.Infinite
                    onStopped: arrows.rotation = 0
                }
            }
            Rectangle {
                id: badge

                readonly property bool good: Updates.state === Updates.UpToDate && !Updates.restartPending && Updates.error.length === 0

                anchors.right: parent.right
                anchors.bottom: parent.bottom
                visible: !root.busy && Updates.state !== Updates.Unknown
                width: 24
                height: 24
                radius: 12
                color: good ? "#0f7b0f" : Updates.error.length > 0 ? "#c42b1c" : "#9d5d00"
                border.width: 2
                border.color: Kirigami.Theme.backgroundColor

                Glyph {
                    anchors.centerIn: parent
                    implicitWidth: 18
                    implicitHeight: 18
                    name: badge.good ? "checkmark" : Updates.error.length > 0 ? "dismiss" : Updates.restartPending && !root.pending ? "power" : "arrow_download"
                    color: "white"
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3

            Text {
                Layout.fillWidth: true
                text: {
                    switch (Updates.state) {
                    case Updates.Checking:
                        return i18nc("@info:status", "Looking for updates…");
                    case Updates.Installing:
                        return i18nc("@info:status", "Installing updates…");
                    case Updates.Available:
                        return i18nc("@info:status", "Updates available");
                    case Updates.Failed:
                        return i18nc("@info:status", "Something went wrong");
                    case Updates.UpToDate:
                        return Updates.restartPending ? i18nc("@info:status", "Restart needed") : i18nc("@info:status", "You're up to date");
                    default:
                        return i18nc("@info:status", "Look for updates");
                    }
                }
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.5
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
                wrapMode: Text.Wrap
                Accessible.role: Accessible.Heading
            }
            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: {
                    if (Updates.state === Updates.Installing) {
                        return root.firmware ? i18nc("@info", "Keep the computer on and plugged in, and do not unplug the device, until it finishes.")
                                             : i18nc("@info", "You can keep using the computer, and even close this window.");
                    }
                    if (Updates.state === Updates.Checking) {
                        return Updates.step;
                    }
                    if (Updates.restartPending) {
                        return i18nc("@info", "What was installed will be used after restarting.");
                    }
                    return Updates.lastCheck ? i18nc("@info %1 is a date or a time ago", "Last checked: %1", Updates.lastCheck) : "";
                }
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
                wrapMode: Text.Wrap
            }
            QQC2.ProgressBar {
                Layout.fillWidth: true
                Layout.topMargin: 6
                visible: root.busy
                indeterminate: Updates.progress < 0
                value: Math.max(0, Updates.progress)
            }
        }
        QQC2.Button {
            objectName: "check"
            visible: !root.busy
            text: i18nc("@action:button", "Check for updates")
            Accessible.defaultButton: !root.pending && !Updates.restartPending
            onClicked: Updates.check()
        }
        QQC2.Button {
            objectName: "restart"
            visible: Updates.restartPending && Updates.state !== Updates.Installing
            text: i18nc("@action:button", "Restart now")
            Accessible.defaultButton: !root.pending
            onClicked: Updates.restart()
        }
        QQC2.Button {
            objectName: "install"
            visible: root.pending && !root.busy
            text: i18nc("@action:button", "Install all")
            Accessible.defaultButton: true
            onClicked: Updates.install()
        }
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        Layout.bottomMargin: 8
        visible: Updates.error.length > 0 && !root.busy
        type: Kirigami.MessageType.Error
        text: Updates.error
    }

    Repeater {
        model: Updates.items

        UpdateItem {
            required property var modelData

            Layout.fillWidth: true
            update: modelData
            installing: Updates.state === Updates.Installing && !root.firmware
        }
    }

    Text {
        Layout.topMargin: 20
        Layout.bottomMargin: 6
        visible: optional.count > 0
        text: i18nc("@title:group", "Optional updates")
        font.family: Kirigami.Theme.defaultFont.family
        font.pointSize: Kirigami.Theme.defaultFont.pointSize
        font.weight: Font.DemiBold
        color: Kirigami.Theme.textColor
    }
    Repeater {
        id: optional
        model: Updates.optionalItems

        SettingsCard {
            required property var modelData

            Layout.fillWidth: true
            text: modelData.name
            objectName: "firmware"
            actionGlyph: root.busy ? "" : "chevron_right"
            description: modelData.current ? Updates.step : i18nc("@info %1 are versions", "Firmware %1", modelData.detail)
            glyph: modelData.glyph
            onClicked: {
                if (!root.busy) {
                    firmwareDialog.update = modelData;
                    firmwareDialog.open();
                }
            }
        }
    }
}
