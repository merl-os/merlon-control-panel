import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** The computer, as at the top of the home and System pages of Windows 11. */
RowLayout {
    id: root

    spacing: 20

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

        Text {
            Layout.fillWidth: true
            text: SystemInfo.hostName
            font.family: Kirigami.Theme.defaultFont.family
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.5
            font.weight: Font.DemiBold
            color: Kirigami.Theme.textColor
            elide: Text.ElideRight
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
}
