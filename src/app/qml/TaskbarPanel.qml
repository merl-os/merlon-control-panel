import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** How big and how close together the icons of the taskbar are, and which ones are in sight. */
ColumnLayout {
    id: root

    spacing: 4
    Component.onCompleted: Taskbar.refresh()

    Text {
        Layout.fillWidth: true
        visible: !Taskbar.available
        text: i18nc("@info", "There is no taskbar with the icons of the applications on this desktop.")
        font: Kirigami.Theme.defaultFont
        color: Kirigami.Theme.textColor
        opacity: 0.7
        wrapMode: Text.Wrap
    }
    ColumnLayout {
        Layout.fillWidth: true
        visible: Taskbar.available
        spacing: 4

        ChoiceRow {
            objectName: "size"
            Layout.fillWidth: true
            text: i18nc("@label:listbox", "Size of the taskbar")
            description: i18nc("@info", "The icons of the applications, and the height of the bar with them")
            glyph: "taskbar"
            value: Taskbar.size
            choices: [
                { value: Taskbar.Small, text: i18nc("@item:inlistbox size", "Small") },
                { value: Taskbar.Medium, text: i18nc("@item:inlistbox size", "Medium") },
                { value: Taskbar.Large, text: i18nc("@item:inlistbox size", "Large") }
            ]
            onPicked: value => Taskbar.size = value
        }
        ChoiceRow {
            objectName: "spacing"
            Layout.fillWidth: true
            text: i18nc("@label:listbox", "Space between the icons")
            description: i18nc("@info", "Less leaves room for more applications")
            glyph: "spacing"
            value: Taskbar.spacing
            choices: [
                { value: 0, text: i18nc("@item:inlistbox space between icons", "Compact") },
                { value: 1, text: i18nc("@item:inlistbox space between icons", "Normal") },
                { value: 3, text: i18nc("@item:inlistbox space between icons", "Wide") }
            ]
            onPicked: value => Taskbar.spacing = value
        }

        Text {
            Layout.topMargin: 20
            Layout.bottomMargin: 6
            text: i18nc("@title:group", "Next to the clock")
            font.family: Kirigami.Theme.defaultFont.family
            font.pointSize: Kirigami.Theme.defaultFont.pointSize
            font.weight: Font.DemiBold
            color: Kirigami.Theme.textColor
            visible: Taskbar.hasOwnIcons || Taskbar.hasTray
        }
        ChoiceRow {
            objectName: "systemIcons"
            Layout.fillWidth: true
            visible: Taskbar.hasOwnIcons
            text: i18nc("@label:listbox", "Size of the icons")
            description: i18nc("@info", "Those of the applications in the background, the clipboard, the network, the sound and the notifications")
            glyph: "icons"
            value: Taskbar.systemIconSize
            choices: [
                { value: 16, text: i18nc("@item:inlistbox size", "Small") },
                { value: 20, text: i18nc("@item:inlistbox size", "Medium") },
                { value: 24, text: i18nc("@item:inlistbox size", "Large") }
            ]
            onPicked: value => Taskbar.systemIconSize = value
        }
        SettingRow {
            Layout.fillWidth: true
            visible: Taskbar.hasOwnIcons
            text: i18nc("@option:check", "Show the clipboard")
            description: i18nc("@info", "Whether something is copied, what it is, and when it is cleared")
            glyph: "clipboard"

            QQC2.Switch {
                id: clipboard
                objectName: "showsClipboard"
                Accessible.name: i18nc("@option:check", "Show the clipboard")
                onToggled: Taskbar.showsClipboard = checked
                Component.onCompleted: checked = Taskbar.showsClipboard

                Connections {
                    target: Taskbar
                    function onChanged(): void {
                        clipboard.checked = Taskbar.showsClipboard;
                    }
                }
            }
        }
        SettingRow {
            Layout.fillWidth: true
            visible: Taskbar.hasTray
            text: i18nc("@option:check", "Show all the icons")
            description: i18nc("@info", "Otherwise, the ones that you do not choose are behind an arrow, and come out when they need you")
            glyph: "apps_list_detail"

            QQC2.Switch {
                id: all
                objectName: "showsAll"
                Accessible.name: i18nc("@option:check", "Show all the icons")
                onToggled: Taskbar.showsAll = checked
                Component.onCompleted: checked = Taskbar.showsAll

                Connections {
                    target: Taskbar
                    function onChanged(): void {
                        all.checked = Taskbar.showsAll;
                    }
                }
            }
        }
        SettingsCard {
            objectName: "choose"
            Layout.fillWidth: true
            visible: Taskbar.hasTray && !Taskbar.showsAll
            text: i18nc("@action:button", "Choose the icons in sight")
            description: i18nc("@info", "One by one, those of the applications and those of the system")
            glyph: "options"
            actionGlyph: "window_multiple"
            onClicked: Taskbar.chooseIcons()
        }
        SettingRow {
            Layout.fillWidth: true
            visible: Taskbar.hasOwnIcons
            text: i18nc("@option:check", "Show desktop button")
            description: i18nc("@info", "The corner after the clock hides all the windows, and brings them back")
            glyph: "desktop"

            QQC2.Switch {
                id: corner
                objectName: "showsDesktopButton"
                Accessible.name: i18nc("@option:check", "Show desktop button")
                onToggled: Taskbar.showsDesktopButton = checked
                Component.onCompleted: checked = Taskbar.showsDesktopButton

                Connections {
                    target: Taskbar
                    function onChanged(): void {
                        corner.checked = Taskbar.showsDesktopButton;
                    }
                }
            }
        }
        QQC2.Button {
            objectName: "reset"
            Layout.topMargin: 12
            Layout.alignment: Qt.AlignRight
            enabled: !Taskbar.isDefault
            text: i18nc("@action:button", "Restore defaults")
            onClicked: Taskbar.reset()
        }
    }
}
