import QtQuick
import org.kde.kirigami as Kirigami

/** Windows 11 style surface: slightly raised from the page, with a hairline border. */
Rectangle {
    property bool hovered: false
    property bool pressed: false

    readonly property color ink: Kirigami.Theme.textColor

    radius: 6
    color: Qt.alpha(ink, pressed ? 0.03 : hovered ? 0.09 : 0.055)
    border.width: 1
    border.color: Qt.alpha(ink, 0.08)

    Behavior on color {
        ColorAnimation { duration: Kirigami.Units.shortDuration }
    }
}
