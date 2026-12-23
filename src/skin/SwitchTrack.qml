import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

/** Windows 11 switch: outlined when off, filled with the accent colour when on. */
Rectangle {
    id: root

    property T.AbstractButton button
    /** From 0 (off) to 1 (on). */
    property real position: 0

    readonly property bool on: position > 0.5
    readonly property color ink: Kirigami.Theme.textColor
    readonly property bool hovered: button?.hovered ?? false

    width: 40
    height: 20
    radius: 10
    color: on ? Kirigami.Theme.highlightColor : Qt.alpha(ink, hovered ? 0.08 : 0.03)
    border.width: on ? 0 : 1
    border.color: Qt.alpha(ink, 0.6)

    Rectangle {
        readonly property real size: root.hovered ? 14 : 12
        // The button's own mirroring only moves the text; "on" is always at the end.
        readonly property real end: Application.layoutDirection === Qt.RightToLeft ? 1 - root.position : root.position

        x: 4 + end * (root.width - 8 - width) + (end - 0.5) * (width - 12)
        anchors.verticalCenter: parent.verticalCenter
        width: root.button?.down ? size + 3 : size
        height: size
        radius: size / 2
        color: root.on ? Kirigami.Theme.highlightedTextColor : Qt.alpha(root.ink, 0.75)

        Behavior on x {
            enabled: Kirigami.Units.shortDuration > 0
            NumberAnimation { duration: Kirigami.Units.shortDuration; easing.type: Easing.OutCubic }
        }
    }
}
