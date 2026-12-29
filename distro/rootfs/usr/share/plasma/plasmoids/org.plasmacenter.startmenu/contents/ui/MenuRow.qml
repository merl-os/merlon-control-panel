import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/** Application, file or search result in a list. */
MouseArea {
    id: root

    required property int index
    required property var model
    property bool highlighted: false
    property int iconSize: 24
    readonly property string detail: model.description ?? ""
    signal menuRequested(position: point)

    height: 40
    hoverEnabled: true
    Accessible.name: model.display ?? ""
    Accessible.role: Accessible.Button

    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: 4
        color: Qt.alpha(Kirigami.Theme.textColor, root.pressed ? 0.04 : root.containsMouse || root.highlighted ? 0.07 : 0)

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            visible: root.highlighted
            width: 3
            height: 16
            radius: 1.5
            color: Kirigami.Theme.highlightColor
        }
    }
    Kirigami.Icon {
        id: icon
        anchors {
            left: parent.left
            leftMargin: 12
            verticalCenter: parent.verticalCenter
        }
        width: root.iconSize
        height: root.iconSize
        source: root.model.decoration
        animated: false
    }
    Column {
        anchors {
            left: icon.right
            leftMargin: 12
            right: parent.right
            rightMargin: 12
            verticalCenter: parent.verticalCenter
        }
        PlasmaComponents.Label {
            width: parent.width
            text: root.model.display ?? ""
            textFormat: Text.PlainText
            elide: Text.ElideRight
        }
        PlasmaComponents.Label {
            width: parent.width
            visible: text.length > 0 && root.height >= 44
            text: root.detail
            textFormat: Text.PlainText
            font: Kirigami.Theme.smallFont
            opacity: 0.7
            elide: Text.ElideRight
        }
    }
    // Apart, so that the right button never opens it. The press has to stay here: if it went on to what is behind,
    // the menu would close as soon as it opens.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onPressed: event => root.menuRequested(Qt.point(event.x, event.y))
    }
}
