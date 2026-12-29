pragma Singleton
import QtQuick

/** Sizes and colours that are not those of a control. Main.qml fills in the ones of the theme, which are not known here. */
QtObject {
    property color text: "black"
    property color window: "white"
    property color accent: "#0067c0"
    property color bad: "red"
    property color good: "green"
    readonly property bool dark: window.hslLightness < 0.5

    readonly property color card: dark ? "#2b2b2b" : "#fbfbfd"
    readonly property color tile: dark ? Qt.rgba(1, 1, 1, 0.055) : "#ffffff"
    readonly property color tileHovered: dark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(0, 0, 0, 0.03)
    readonly property color line: dark ? Qt.rgba(1, 1, 1, 0.09) : Qt.rgba(0, 0, 0, 0.09)
    readonly property int radius: 8
    readonly property int slide: 260
}
