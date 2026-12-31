import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

/** A button over the colour of the screen, where those of the theme do not go. */
T.AbstractButton {
    id: root

    /** The one that is expected to be pressed. */
    property bool main: false
    property bool danger: false

    implicitWidth: Math.max(96, Math.ceil(label.implicitWidth) + 28)
    implicitHeight: 34
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    opacity: enabled ? 1 : 0.45
    Accessible.name: text
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    background: Rectangle {
        radius: 4
        color: root.danger ? (root.down ? "#a4262c" : root.hovered ? "#d13438" : "#c42b1c")
            : root.main ? Qt.rgba(1, 1, 1, root.down ? 0.75 : root.hovered ? 0.9 : 1)
            : Qt.rgba(1, 1, 1, root.down ? 0.08 : root.hovered ? 0.24 : 0.15)
        border.width: root.visualFocus ? 2 : 1
        border.color: root.visualFocus ? "white" : Qt.rgba(1, 1, 1, 0.12)

        // Over the white one, the border alone would not be seen.
        Rectangle {
            anchors { fill: parent; margins: -4 }
            visible: root.visualFocus && root.main
            radius: 7
            color: "transparent"
            border.width: 2
            border.color: "white"
        }
    }
    contentItem: Text {
        id: label
        text: root.text
        font.family: Kirigami.Theme.defaultFont.family
        font.pointSize: Kirigami.Theme.defaultFont.pointSize
        color: root.main && !root.danger ? "#1b1b1b" : "white"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        textFormat: Text.PlainText
    }
}
