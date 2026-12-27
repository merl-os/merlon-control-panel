import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

/** Sidebar entry, with the accent-coloured pill Windows 11 uses for the current one. */
T.AbstractButton {
    id: root

    property bool current: false
    required property string glyph

    implicitHeight: 40
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    Accessible.role: Accessible.PageTab
    Accessible.selected: current
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    background: Rectangle {
        radius: 4
        color: Qt.alpha(Kirigami.Theme.textColor, root.down ? 0.04 : root.current ? 0.07 : root.hovered ? 0.05 : 0)
        border.width: root.visualFocus ? 1 : 0
        border.color: Kirigami.Theme.focusColor

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 3
            height: root.current ? 18 : 0
            radius: 1.5
            color: Kirigami.Theme.highlightColor

            Behavior on height {
                NumberAnimation { duration: Kirigami.Units.longDuration; easing.type: Easing.OutCubic }
            }
        }
    }

    contentItem: RowLayout {
        spacing: 12

        Glyph {
            Layout.leftMargin: 12
            implicitWidth: 20
            implicitHeight: 20
            name: root.glyph
        }
        Text {
            Layout.fillWidth: true
            text: root.text
            font: Kirigami.Theme.defaultFont
            color: Kirigami.Theme.textColor
            elide: Text.ElideRight
        }
    }
}
