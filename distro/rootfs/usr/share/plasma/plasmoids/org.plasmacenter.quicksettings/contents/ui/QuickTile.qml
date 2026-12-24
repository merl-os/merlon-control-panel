import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/**
 * Switch with its name below; with a page, half of it opens what there is to choose from. The settings
 * never open from a plain click, only from the right button.
 */
T.AbstractButton {
    id: root

    property bool hasPage: false
    /** Drawing for what has no icon. */
    property alias glyph: glyph.sourceComponent
    readonly property color ink: checked ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor

    signal pageRequested
    signal settingsRequested

    implicitWidth: 96
    implicitHeight: 48 + 6 + label.implicitHeight
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    Accessible.name: text
    Accessible.role: Accessible.CheckBox
    Accessible.checked: checked
    Keys.onReturnPressed: click()
    Keys.onRightPressed: event => {
        event.accepted = hasPage;
        if (hasPage) {
            pageRequested();
        }
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: root.settingsRequested()
    }

    background: Item {
        Rectangle {
            width: parent.width
            height: 48
            radius: 4
            color: {
                const strength = root.down ? 0.8 : root.hovered ? 0.9 : 1;
                return root.checked ? Qt.alpha(Kirigami.Theme.highlightColor, strength) : Qt.alpha(Kirigami.Theme.textColor, root.down ? 0.04 : root.hovered ? 0.1 : 0.07);
            }
            border.width: root.visualFocus ? 2 : 1
            border.color: root.visualFocus ? Kirigami.Theme.focusColor : Qt.alpha(Kirigami.Theme.textColor, 0.08)

            Rectangle {
                anchors.centerIn: parent
                visible: root.hasPage
                width: 1
                height: parent.height
                color: Qt.alpha(root.ink, 0.15)
            }
        }
    }
    contentItem: Item {
        Kirigami.Icon {
            id: icon
            x: (root.hasPage ? parent.width / 4 : parent.width / 2) - width / 2
            y: 24 - height / 2
            width: 20
            height: 20
            roundToIconSize: false
            source: root.icon.name
            isMask: true
            color: root.ink
        }
        Loader {
            id: glyph
            anchors.centerIn: icon
        }
        MouseArea {
            x: parent.width / 2
            width: parent.width / 2
            height: 48
            visible: root.hasPage
            hoverEnabled: true
            onClicked: root.pageRequested()
            Accessible.name: i18nc("@action:button %1 is what is set there", "Options of %1", root.text)
            Accessible.role: Accessible.Button

            Kirigami.Icon {
                anchors.centerIn: parent
                width: 16
                height: 16
                source: "arrow-right-symbolic"
                isMask: true
                color: root.ink
            }
        }
        PlasmaComponents.Label {
            id: label
            y: 54
            width: parent.width
            text: root.text
            textFormat: Text.PlainText
            font: Kirigami.Theme.smallFont
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
        }
    }
}
