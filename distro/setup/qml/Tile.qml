import QtQuick

/** The surface of what can be pressed: the one chosen has a thick outline. */
Rectangle {
    property bool chosen: false
    property bool hovered: false
    property bool focused: false

    radius: Look.radius
    color: hovered ? Look.tileHovered : Look.tile
    border.width: chosen ? 2 : 1
    border.color: chosen ? Look.accent : Look.line

    Rectangle {
        anchors { fill: parent; margins: -4 }
        visible: parent.focused
        radius: parent.radius + 4
        color: "transparent"
        border.width: 2
        border.color: Look.text
    }
}
