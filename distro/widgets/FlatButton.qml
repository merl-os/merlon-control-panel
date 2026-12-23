import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/** Small button with just an icon. */
T.AbstractButton {
    id: root

    property color ink: Kirigami.Theme.textColor

    implicitWidth: 28
    implicitHeight: 28
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: text
    Keys.onReturnPressed: click()

    background: Rectangle {
        radius: 4
        color: Qt.alpha(root.ink, root.down ? 0.05 : root.hovered || root.visualFocus ? 0.09 : 0)
    }
    contentItem: Item {
        Kirigami.Icon {
            anchors.centerIn: parent
            width: 16
            height: 16
            source: root.icon.name
            isMask: true
            color: root.ink
            opacity: root.hovered ? 1 : 0.75
        }
    }
    PlasmaComponents.ToolTip.text: text
    PlasmaComponents.ToolTip.visible: hovered && text.length > 0
    PlasmaComponents.ToolTip.delay: Kirigami.Units.toolTipDelay
}
