import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Page {
    id: page

    readonly property var accents: ["", "#0f9d8a", "#2f9e44", "#e0861a", "#e5484d", "#d6409f", "#8250df", "#5b6b80"]
    readonly property string wallpaper: Setup.wallpaper || (Setup.wallpapers[0]?.id ?? "")

    art: "look"
    title: i18nc("@title", "Make it yours")
    detail: i18nc("@info", "All of this can be changed later in Settings, in Personalization.")
    spacing: 14

    function shown(): void {
        light.forceActiveFocus();
    }

    component Mode: QQC2.AbstractButton {
        id: mode
        property bool night: false
        readonly property var picture: Setup.wallpapers.find(one => one.id === page.wallpaper)

        Layout.fillWidth: true
        Layout.preferredWidth: 1
        implicitHeight: 142
        checkable: false
        hoverEnabled: true
        Accessible.role: Accessible.RadioButton
        Accessible.checked: Setup.dark === night
        onClicked: Setup.dark = night
        Keys.onReturnPressed: page.next()

        background: Tile {
            chosen: Setup.dark === mode.night
            hovered: mode.hovered
            focused: mode.visualFocus
        }
        contentItem: Item {
            Kirigami.ShadowedImage {
                id: desk
                anchors { left: parent.left; right: parent.right; top: parent.top; margins: 6 }
                height: parent.height - 42
                radius: 5
                fillMode: Image.PreserveAspectCrop
                sourceSize.width: 480
                asynchronous: true
                source: (mode.night ? mode.picture?.dark : mode.picture?.light) ?? ""

                // A small window and the taskbar.
                Rectangle {
                    anchors { left: parent.left; top: parent.top; leftMargin: parent.width * 0.14; topMargin: 12 }
                    width: parent.width * 0.5
                    height: parent.height * 0.52
                    radius: 4
                    color: mode.night ? "#2b2b2b" : "#fbfbfd"
                    border.color: mode.night ? "#454545" : "#d5d8de"

                    Column {
                        anchors { left: parent.left; top: parent.top; margins: 8 }
                        spacing: 5
                        Rectangle { width: 26; height: 4; radius: 2; color: Setup.accent || (mode.night ? "#4cc2ff" : "#0067c0") }
                        Rectangle { width: 52; height: 3; radius: 1.5; color: mode.night ? "#6d6d6d" : "#c9cdd6" }
                        Rectangle { width: 40; height: 3; radius: 1.5; color: mode.night ? "#6d6d6d" : "#c9cdd6" }
                    }
                }
                Rectangle {
                    anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                    height: 13
                    color: mode.night ? "#e01f1f24" : "#e0f3f5fa"
                    bottomLeftRadius: 5
                    bottomRightRadius: 5

                    Row {
                        anchors.centerIn: parent
                        spacing: 4
                        Repeater {
                            model: 5
                            Rectangle {
                                required property int index
                                width: 6
                                height: 6
                                radius: 1.5
                                color: index === 0 ? (Setup.accent || (mode.night ? "#4cc2ff" : "#0067c0")) : (mode.night ? "#8b8f99" : "#8d95a5")
                            }
                        }
                    }
                }
            }
            Words {
                anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 9 }
                text: mode.text
                strong: Setup.dark === mode.night
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        Mode {
            id: light
            focus: true
            text: i18nc("@option:radio theme", "Light")
        }
        Mode {
            night: true
            text: i18nc("@option:radio theme", "Dark")
        }
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 10

        Words {
            Layout.fillWidth: true
            text: i18nc("@label", "Accent color")
        }
        Repeater {
            model: page.accents

            QQC2.AbstractButton {
                id: dot
                required property string modelData
                readonly property bool chosen: Setup.accent === modelData

                implicitWidth: 26
                implicitHeight: 26
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData || i18nc("@option:radio accent color", "The one of MerlOS")
                Accessible.checked: chosen
                onClicked: Setup.accent = modelData

                background: Rectangle {
                    radius: 13
                    color: "transparent"
                    border.width: 2
                    border.color: dot.visualFocus ? Look.text : dot.chosen ? center.color : "transparent"

                    Rectangle {
                        id: center
                        anchors { fill: parent; margins: 4 }
                        radius: width / 2
                        color: dot.modelData || (Look.dark ? "#4cc2ff" : "#0067c0")
                    }
                }
            }
        }
    }
    Words {
        text: i18nc("@label", "Background")
    }
    ListView {
        id: backgrounds
        Layout.fillWidth: true
        implicitHeight: 74
        Layout.topMargin: -6
        orientation: ListView.Horizontal
        spacing: 8
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        model: Setup.wallpapers
        QQC2.ScrollBar.horizontal: QQC2.ScrollBar {}

        delegate: QQC2.AbstractButton {
            id: thumb
            required property var modelData

            width: 104
            height: 62
            Accessible.role: Accessible.RadioButton
            Accessible.name: modelData.name
            Accessible.checked: page.wallpaper === modelData.id
            onClicked: Setup.wallpaper = modelData.id
            onActiveFocusChanged: {
                if (activeFocus) {
                    backgrounds.positionViewAtIndex(thumb.ListView.view.model.indexOf(modelData), ListView.Contain);
                }
            }

            background: Tile {
                radius: 6
                chosen: page.wallpaper === thumb.modelData.id
                focused: thumb.visualFocus
                Kirigami.ShadowedImage {
                    anchors { fill: parent; margins: 4 }
                    radius: 3
                    fillMode: Image.PreserveAspectCrop
                    sourceSize.width: 220
                    asynchronous: true
                    source: Setup.dark ? thumb.modelData.dark : thumb.modelData.light
                }
            }
        }
    }
    RowLayout {
        Layout.fillWidth: true
        visible: Setup.scale > 0
        spacing: 12

        Words {
            Layout.fillWidth: true
            text: i18nc("@label:listbox", "Size of the text and the windows")
        }
        QQC2.ComboBox {
            readonly property var sizes: [100, 125, 150, 175, 200, 225, 250, 300]
            model: sizes.map(size => i18nc("@item:inlistbox scale of the screen", "%1%", size))
            currentIndex: sizes.reduce((best, size, i) => Math.abs(size - Setup.scale) < Math.abs(sizes[best] - Setup.scale) ? i : best, 0)
            Accessible.name: i18nc("@label:listbox", "Size of the text and the windows")
            onActivated: index => Setup.scale = sizes[index]
        }
    }
    Item {
        Layout.fillHeight: true
    }
}
