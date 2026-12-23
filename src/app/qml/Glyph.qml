import QtQuick
import org.kde.kirigami as Kirigami

/** One of our own icons: in the colour of the text or, those of the sidebar, in several. */
Kirigami.Icon {
    /** Name of a file in src/app/icons, such as "folder" or "color/wifi". */
    property string name
    /** From the icon theme, for what has no icon of ours. */
    property string fallbackIcon

    readonly property bool ours: name.length > 0

    implicitWidth: 20
    implicitHeight: 20
    source: ours ? Qt.resolvedUrl(`../icons/${name}.svg`) : fallbackIcon
    isMask: ours && !name.startsWith("color/")
    color: Kirigami.Theme.textColor
}
