import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Page {
    id: page

    title: i18nc("@title", "Choose your picture")
    detail: i18nc("@info", "It goes with your name in the Start menu and when you sign in. In Settings you can use a photo of yours.")

    // For whoever hears them instead of seeing them.
    readonly property var names: ({
        Astronaut: i18nc("@option:radio picture of the user", "Astronaut"),
        Bear: i18nc("@option:radio picture of the user", "Bear"),
        Blackbird: i18nc("@option:radio picture of the user", "Blackbird"),
        Cat: i18nc("@option:radio picture of the user", "Cat"),
        Fox: i18nc("@option:radio picture of the user", "Fox"),
        Frog: i18nc("@option:radio picture of the user", "Frog"),
        Knight: i18nc("@option:radio picture of the user", "Knight"),
        Koala: i18nc("@option:radio picture of the user", "Koala"),
        Octopus: i18nc("@option:radio picture of the user", "Octopus"),
        Owl: i18nc("@option:radio picture of the user", "Owl"),
        Panda: i18nc("@option:radio picture of the user", "Panda"),
        Penguin: i18nc("@option:radio picture of the user", "Penguin"),
        Rabbit: i18nc("@option:radio picture of the user", "Rabbit"),
        Robot: i18nc("@option:radio picture of the user", "Robot"),
        Tiger: i18nc("@option:radio picture of the user", "Tiger"),
        Tower: i18nc("@option:radio picture of the user", "Tower"),
    })

    function shown(): void {
        grid.currentIndex = Math.max(0, Setup.avatars.findIndex(one => String(one) === String(Setup.avatar)));
        grid.forceActiveFocus();
    }

    GridView {
        id: grid
        objectName: "avatars"

        readonly property int columns: Math.max(3, Math.floor(width / 92))

        Layout.fillWidth: true
        Layout.fillHeight: true
        focus: true
        clip: true
        activeFocusOnTab: true
        boundsBehavior: Flickable.StopAtBounds
        cellWidth: Math.floor(width / columns)
        cellHeight: cellWidth
        model: Setup.avatars
        Accessible.role: Accessible.List
        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}
        onCurrentIndexChanged: {
            if (activeFocus) {
                Setup.avatar = Setup.avatars[currentIndex];
            }
        }
        Keys.onReturnPressed: page.next()

        delegate: Item {
            id: cell
            required property url modelData
            required property int index
            readonly property string file: decodeURIComponent(String(modelData)).split("/").pop().replace(".png", "")
            readonly property bool chosen: String(Setup.avatar) === String(modelData)

            width: grid.cellWidth
            height: grid.cellHeight
            Accessible.role: Accessible.RadioButton
            Accessible.name: page.names[file] ?? file
            Accessible.checked: chosen
            Accessible.onPressAction: Setup.avatar = modelData

            Rectangle {
                anchors.centerIn: picture
                width: picture.width + 10
                height: width
                radius: width / 2
                color: "transparent"
                border.width: 3
                border.color: cell.chosen ? Look.accent : "transparent"
            }
            Portrait {
                id: picture
                anchors.centerIn: parent
                width: parent.width - 18
                height: width
                source: cell.modelData
                scale: hover.hovered && !cell.chosen ? 1.04 : 1
                Behavior on scale {
                    NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                }
            }
            HoverHandler {
                id: hover
            }
            TapHandler {
                onTapped: {
                    grid.currentIndex = cell.index;
                    Setup.avatar = cell.modelData;
                }
            }
        }
    }
}
