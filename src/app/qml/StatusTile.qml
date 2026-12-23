import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

/** Shortcut with an icon and two lines, like those next to the computer in Windows 11. */
T.AbstractButton {
    id: root

    property string glyph
    property string status

    implicitWidth: implicitContentWidth + 24
    implicitHeight: 56
    padding: 12
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    Accessible.description: status
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    background: Rectangle {
        radius: 4
        color: Qt.alpha(Kirigami.Theme.textColor, root.down ? 0.04 : root.hovered ? 0.06 : 0)
        border.width: root.visualFocus ? 1 : 0
        border.color: Kirigami.Theme.focusColor
    }
    contentItem: RowLayout {
        spacing: 12

        Glyph {
            implicitWidth: 28
            implicitHeight: 28
            name: root.glyph
        }
        ColumnLayout {
            spacing: 1

            Text {
                text: root.text
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
            }
            Text {
                text: root.status
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
            }
        }
    }
}
