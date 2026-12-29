import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/** Pinned application: its icon over its name. */
MouseArea {
    id: root

    required property int index
    required property var model
    property bool highlighted: false
    signal menuRequested(position: point)

    hoverEnabled: true
    Accessible.name: model.display ?? ""
    Accessible.role: Accessible.Button

    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: 4
        color: Qt.alpha(Kirigami.Theme.textColor, root.pressed ? 0.04 : root.containsMouse || root.highlighted ? 0.07 : 0)
    }
    Kirigami.Icon {
        id: icon
        anchors {
            top: parent.top
            topMargin: 12
            horizontalCenter: parent.horizontalCenter
        }
        width: 32
        height: 32
        source: root.model.decoration
        animated: false
        scale: root.pressed ? 0.88 : 1
        Behavior on scale {
            NumberAnimation {
                duration: Kirigami.Units.shortDuration
            }
        }
    }
    PlasmaComponents.Label {
        anchors {
            top: icon.bottom
            topMargin: 6
            left: parent.left
            right: parent.right
            leftMargin: 6
            rightMargin: 6
        }
        text: root.model.display ?? ""
        textFormat: Text.PlainText
        font: Kirigami.Theme.smallFont
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        maximumLineCount: 2
        wrapMode: Text.Wrap
        lineHeight: 0.95
    }
    // Apart, so that the right button never opens it. The press has to stay here: if it went on to what is behind,
    // the menu would close as soon as it opens.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onPressed: event => root.menuRequested(Qt.point(event.x, event.y))
    }
}
