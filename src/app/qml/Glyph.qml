import QtQuick
import org.kde.kirigami as Kirigami

/**
 * One of our own icons: in the colour of the text or, those of the sidebar, in several.
 *
 * The drawing takes four fifths of its place: 24 is for the icon of a row, which has to weigh as
 * much as its two lines of text, and 20 for the one that goes with a control, like an arrow.
 */
Kirigami.Icon {
    /** Name of a file in src/app/icons, such as "folder" or "color/wifi". */
    property string name
    /** From the icon theme, for what has no icon of ours. */
    property string fallbackIcon

    readonly property bool ours: name.length > 0

    implicitWidth: 24
    implicitHeight: 24
    // Otherwise it goes down to the next size of an icon theme: 20 would be 16.
    roundToIconSize: false
    source: ours ? Qt.resolvedUrl(`../icons/${name}.svg`) : fallbackIcon
    isMask: ours && !name.startsWith("color/")
    color: Kirigami.Theme.textColor
}
