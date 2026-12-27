import QtQuick
import org.kde.kirigami as Kirigami

/**
 * One of our own icons, in the colour of the text, or one of the icon theme in its own colours, like those of the sidebar.
 *
 * The drawing takes four fifths of its place: 24 is for the icon of a row, which has to weigh as
 * much as its two lines of text, and 20 for the one that goes with a control, like an arrow.
 */
Kirigami.Icon {
    /** Name of a file in src/app/icons, such as "folder", or of the theme, such as "preferences-security": only theirs have a hyphen. */
    property string name
    /** From the icon theme, for what has no icon of ours. */
    property string fallbackIcon

    readonly property bool ours: name.length > 0 && !name.includes("-")

    implicitWidth: 24
    implicitHeight: 24
    // Otherwise it goes down to the next size of an icon theme: 20 would be 16.
    roundToIconSize: false
    source: ours ? Qt.resolvedUrl(`../icons/${name}.svg`) : name || fallbackIcon
    // KDE has no name for these two, so the other themes do not have them.
    fallback: ({"merlon-home": "go-home", "merlon-computer": "computer-laptop"})[name] ?? "unknown"
    isMask: ours
    color: Kirigami.Theme.textColor
}
