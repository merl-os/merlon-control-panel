import QtQuick

/** Circle with a half of each colour: no icon of the theme says "dark mode". */
Rectangle {
    id: root

    property color ink

    implicitWidth: 16
    implicitHeight: 16
    radius: width / 2
    color: "transparent"
    border.color: ink

    Item {
        x: parent.width / 2
        width: parent.width / 2
        height: parent.height
        clip: true

        Rectangle {
            x: -parent.width
            width: 2 * parent.width
            height: parent.height
            radius: height / 2
            color: root.ink
        }
    }
}
