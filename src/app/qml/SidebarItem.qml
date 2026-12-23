import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

/** Sidebar entry, with the accent-coloured pill Windows 11 uses for the current one. */
T.AbstractButton {
    id: root

    property bool current: false

    implicitHeight: 38
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    Accessible.role: Accessible.PageTab
    Accessible.selected: current
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    background: Rectangle {
        radius: 5
        color: Qt.alpha(Kirigami.Theme.textColor, root.down ? 0.05 : root.current ? 0.09 : root.hovered ? 0.06 : 0)
        border.width: root.visualFocus ? 1 : 0
        border.color: Kirigami.Theme.focusColor

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 3
            height: root.current ? 16 : 0
            radius: 1.5
            color: Kirigami.Theme.highlightColor

            Behavior on height {
                NumberAnimation { duration: Kirigami.Units.longDuration; easing.type: Easing.OutCubic }
            }
        }
    }

    contentItem: RowLayout {
        spacing: 14

        Kirigami.Icon {
            Layout.leftMargin: 14
            implicitWidth: 18
            implicitHeight: 18
            source: root.icon.name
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
