import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core
import org.plasmacenter.skin

Card {
    implicitHeight: 96

    RowLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 18

        Kirigami.Icon {
            implicitWidth: 56
            implicitHeight: 56
            source: SystemInfo.osLogo
            fallback: "computer"
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: SystemInfo.hostName
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.4
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: SystemInfo.osName
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
                elide: Text.ElideRight
            }
        }
    }
}
