import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/** Button as wide as its place, like those at the bottom of a notification. */
T.AbstractButton {
    id: root

    property bool primary: false

    implicitWidth: label.implicitWidth + 24
    implicitHeight: 32
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: text
    Keys.onReturnPressed: click()

    background: Rectangle {
        radius: 4
        color: root.primary ? Qt.alpha(Kirigami.Theme.highlightColor, root.down ? 0.8 : root.hovered ? 0.9 : 1)
                            : Qt.alpha(Kirigami.Theme.textColor, root.down ? 0.05 : root.hovered || root.visualFocus ? 0.12 : 0.08)
        border.width: 1
        border.color: root.visualFocus ? Kirigami.Theme.focusColor : Qt.alpha(Kirigami.Theme.textColor, 0.07)
    }
    contentItem: PlasmaComponents.Label {
        id: label
        text: root.text
        textFormat: Text.PlainText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        color: root.primary ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
    }
}
