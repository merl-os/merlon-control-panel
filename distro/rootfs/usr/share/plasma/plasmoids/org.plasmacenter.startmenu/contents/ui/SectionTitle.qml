import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/** Title of a part of the menu, with an optional small button at its end. */
Item {
    id: root

    property string text
    property string action
    property string actionIcon
    property bool actionIconFirst: false
    signal triggered

    implicitHeight: 28

    PlasmaComponents.Label {
        anchors {
            left: parent.left
            leftMargin: 12
            verticalCenter: parent.verticalCenter
        }
        text: root.text
        font.weight: Font.DemiBold
    }
    FooterButton {
        id: button
        anchors {
            right: parent.right
            rightMargin: 12
            verticalCenter: parent.verticalCenter
        }
        visible: root.action.length > 0
        implicitHeight: 26
        text: root.action
        onClicked: root.triggered()
        background: Rectangle {
            radius: 4
            color: button.down ? Qt.alpha(Kirigami.Theme.textColor, 0.04) : button.hovered ? Qt.alpha(Kirigami.Theme.textColor, 0.09) : Qt.alpha(Kirigami.Theme.textColor, 0.05)
            border.width: button.visualFocus ? 2 : 1
            border.color: button.visualFocus ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, 0.08)
        }
        contentItem: Row {
            spacing: 6
            layoutDirection: root.actionIconFirst ? Qt.RightToLeft : Qt.LeftToRight
            PlasmaComponents.Label {
                anchors.verticalCenter: parent?.verticalCenter
                text: root.action
                font: Kirigami.Theme.smallFont
            }
            Kirigami.Icon {
                anchors.verticalCenter: parent?.verticalCenter
                width: 12
                height: 12
                source: root.actionIcon
            }
        }
    }
}
