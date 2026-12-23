import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

/** Flat button of the bottom bar. */
T.AbstractButton {
    id: root

    implicitWidth: contentItem.implicitWidth + 2 * padding
    implicitHeight: 40
    padding: 8
    hoverEnabled: true
    Accessible.name: text
    background: Rectangle {
        radius: 4
        color: Qt.alpha(Kirigami.Theme.textColor, root.down ? 0.04 : root.hovered || root.visualFocus ? 0.07 : 0)
    }
}
