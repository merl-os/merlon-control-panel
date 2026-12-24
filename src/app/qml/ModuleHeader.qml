import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.core
import org.plasmacenter.skin

Rectangle {
    implicitWidth: 600
    implicitHeight: title.implicitHeight + 40

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window
    color: Kirigami.Theme.backgroundColor

    PageTitle {
        id: title
        anchors.left: parent.left
        anchors.right: link.visible ? link.left : parent.right
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.verticalCenter: parent.verticalCenter
    }

    // The same thing, but how it is being used now.
    T.AbstractButton {
        id: link
        objectName: "taskManager"

        readonly property url page: TaskManager.about(Navigator.module)

        anchors.right: parent.right
        anchors.rightMargin: 24
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: glyph.width + label.implicitWidth + 34
        implicitHeight: 32
        visible: page.toString().length > 0
        hoverEnabled: true
        focusPolicy: Qt.StrongFocus
        text: i18nc("@action:button another application", "Task Manager")
        Keys.onReturnPressed: click()
        Keys.onEnterPressed: click()
        onClicked: Qt.openUrlExternally(page)

        background: Card {
            hovered: link.hovered
            pressed: link.down
            border.color: link.visualFocus ? Kirigami.Theme.focusColor : Qt.alpha(ink, 0.08)
        }
        contentItem: Item {
            Glyph {
                id: glyph
                x: 11
                anchors.verticalCenter: parent.verticalCenter
                implicitWidth: 16
                implicitHeight: 16
                name: "pulse"
            }
            Text {
                id: label
                anchors.left: glyph.right
                anchors.leftMargin: 9
                anchors.verticalCenter: parent.verticalCenter
                text: link.text
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
            }
        }
    }
}
