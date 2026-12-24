import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami

/** Icon, slider and, if there is more to it, a way to the rest of its settings. */
RowLayout {
    id: root

    property string name
    /** What a click on the icon does, if anything. */
    property string iconText
    property alias icon: button.icon
    property alias from: slider.from
    property alias to: slider.to
    property real value: 0
    property bool hasPage: false

    signal moved(int value)
    signal iconClicked
    signal pageRequested

    spacing: 8

    Item {
        implicitWidth: button.implicitWidth
        implicitHeight: button.implicitHeight
        visible: !button.visible

        Kirigami.Icon {
            anchors.centerIn: parent
            width: 20
            height: 20
            roundToIconSize: false
            source: button.icon.name
            isMask: true
            color: Kirigami.Theme.textColor
            opacity: 0.75
        }
    }
    FlatButton {
        id: button
        visible: root.iconText.length > 0
        text: root.iconText
        onClicked: root.iconClicked()
    }
    T.Slider {
        id: slider
        Layout.fillWidth: true
        Accessible.name: root.name
        // Rounded so that writing it down does not move it again.
        stepSize: Math.max(1, Math.round((to - from) / 100))
        onMoved: root.moved(Math.round(value))
        implicitHeight: 28
        hoverEnabled: true
        focusPolicy: Qt.TabFocus
        wheelEnabled: true

        background: Rectangle {
            x: 10
            anchors.verticalCenter: parent.verticalCenter
            width: slider.width - 20
            height: 4
            radius: 2
            color: Qt.alpha(Kirigami.Theme.textColor, 0.35)

            Rectangle {
                width: slider.visualPosition * parent.width
                height: 4
                radius: 2
                color: Kirigami.Theme.highlightColor
            }
        }
        // The dot grows under the pointer and shrinks when it is pressed.
        handle: Rectangle {
            x: slider.visualPosition * (slider.width - width)
            anchors.verticalCenter: parent.verticalCenter
            width: 20
            height: 20
            radius: 10
            color: Kirigami.ColorUtils.brightnessForColor(Kirigami.Theme.backgroundColor) === Kirigami.ColorUtils.Light ? "#ffffff" : "#454545"
            border.width: slider.visualFocus ? 2 : 1
            border.color: slider.visualFocus ? Kirigami.Theme.focusColor : Qt.alpha(Kirigami.Theme.textColor, 0.12)

            Rectangle {
                anchors.centerIn: parent
                width: slider.pressed ? 9 : slider.hovered ? 14 : 11
                height: width
                radius: width / 2
                color: Kirigami.Theme.highlightColor

                Behavior on width {
                    NumberAnimation {
                        duration: Kirigami.Units.shortDuration
                    }
                }
            }
        }

        // What it controls also changes on its own, but not under the finger of the user.
        Binding on value {
            value: root.value
            when: !slider.pressed
            restoreMode: Binding.RestoreNone
        }
    }
    FlatButton {
        visible: root.hasPage
        icon.name: "arrow-right-symbolic"
        text: i18nc("@action:button %1 is what is set there", "Options of %1", root.name)
        onClicked: root.pageRequested()
    }
}
