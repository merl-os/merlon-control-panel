import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** The computer, as at the top of the home and System pages of Windows 11. */
RowLayout {
    id: root

    /** Also show how the network is and a way to the updates. */
    property bool shortcuts: false

    spacing: 20
    Component.onCompleted: {
        if (shortcuts) {
            Updates.load();
        }
    }

    RenameDialog {
        id: renameDialog
    }

    Rectangle {
        id: screen

        readonly property url wallpaper: SystemInfo.wallpaper(Kirigami.Theme.textColor.hslLightness > 0.5)

        implicitWidth: 176
        implicitHeight: 104
        radius: 8
        color: "black"

        Kirigami.ShadowedImage {
            anchors.fill: parent
            anchors.margins: 4
            radius: 5
            color: Kirigami.Theme.highlightColor
            source: screen.wallpaper
            sourceSize.width: 2 * width
            fillMode: Image.PreserveAspectCrop
        }
        Kirigami.Icon {
            anchors.centerIn: parent
            visible: screen.wallpaper.toString().length === 0
            implicitWidth: 48
            implicitHeight: 48
            source: SystemInfo.osLogo
            fallback: "computer"
        }
    }
    ColumnLayout {
        Layout.fillWidth: true
        spacing: 3

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                Layout.fillWidth: true
                // The pencil goes right after the name, however short it is.
                Layout.maximumWidth: Math.ceil(implicitWidth)
                text: HostName.name
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.5
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
                elide: Text.ElideRight
            }
            T.AbstractButton {
                id: rename
                objectName: "rename"

                implicitWidth: 28
                implicitHeight: 28
                visible: HostName.canRename
                hoverEnabled: true
                focusPolicy: Qt.StrongFocus
                text: i18nc("@action:button", "Rename this computer")
                Keys.onReturnPressed: click()
                Keys.onEnterPressed: click()
                onClicked: renameDialog.open()

                background: Rectangle {
                    radius: 4
                    color: Qt.alpha(Kirigami.Theme.textColor, rename.down ? 0.04 : rename.hovered ? 0.08 : 0)
                    border.width: rename.visualFocus ? 1 : 0
                    border.color: Kirigami.Theme.focusColor
                }
                contentItem: Item {
                    Glyph {
                        anchors.centerIn: parent
                        implicitWidth: 20
                        implicitHeight: 20
                        name: "pen"
                        opacity: 0.8
                    }
                }

                QQC2.ToolTip.text: text
                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
            }
            Item {
                Layout.fillWidth: true
            }
        }
        Repeater {
            model: [SystemInfo.model, SystemInfo.osName].filter(line => line.length > 0)

            Text {
                required property string modelData

                Layout.fillWidth: true
                text: modelData
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
                elide: Text.ElideRight
            }
        }
    }
    StatusTile {
        visible: root.shortcuts && root.width > 640 && SystemInfo.network !== SystemInfo.UnknownNetwork
        glyph: SystemInfo.network === SystemInfo.Online ? "preferences-system-network" : "wifi_off"
        text: Catalog.section("network").name
        status: SystemInfo.network === SystemInfo.Online ? i18nc("@info:status network", "Connected") : i18nc("@info:status network", "Not connected")
        onClicked: Navigator.openSection("network")
    }
    StatusTile {
        visible: root.shortcuts && root.width > 640
        glyph: "system-software-update"
        text: Catalog.section("update").name
        status: {
            if (Updates.state === Updates.Installing) {
                return i18nc("@info:status", "Installing updates…");
            }
            if (Updates.state === Updates.Checking) {
                return i18nc("@info:status", "Looking for updates…");
            }
            if (Updates.restartPending) {
                return i18nc("@info:status", "Restart needed");
            }
            if (Updates.items.length > 0) {
                return i18nc("@info:status", "Updates available");
            }
            return Updates.lastCheck ? i18nc("@info %1 is a date or a time ago", "Last checked: %1", Updates.lastCheck) : i18nc("@info", "Updates and frequency");
        }
        onClicked: Navigator.openSection("update")
    }
}
