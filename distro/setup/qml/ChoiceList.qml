import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** A long list to choose one from, with a box to look for it. */
ColumnLayout {
    id: list

    /** {id, name} each. */
    property var model: []
    property string current
    property string searchHint
    signal picked(string id)
    signal accepted()

    readonly property var shown: {
        const text = plain(search.text);
        return text ? model.filter(one => plain(one.name).includes(text) || one.id.toLowerCase().startsWith(text)) : model;
    }

    function plain(text: string): string {
        return text.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().trim();
    }
    function reveal(): void {
        view.currentIndex = shown.findIndex(one => one.id === current);
        view.positionViewAtIndex(Math.max(0, view.currentIndex), ListView.Center);
    }
    function begin(): void {
        search.clear();
        search.forceActiveFocus();
        Qt.callLater(reveal);
    }

    spacing: 8
    onModelChanged: Qt.callLater(reveal)
    onShownChanged: Qt.callLater(reveal)

    Kirigami.SearchField {
        id: search
        Layout.fillWidth: true
        focus: true
        placeholderText: list.searchHint
        Keys.onDownPressed: view.move(1)
        Keys.onUpPressed: view.move(-1)
        onAccepted: {
            if (search.text && list.shown.length === 1) {
                list.picked(list.shown[0].id);
            }
        }
        Keys.onReturnPressed: event => {
            if (search.text && list.shown.length === 1) {
                list.picked(list.shown[0].id);
            }
            list.accepted();
        }
    }
    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: Look.radius
        color: Look.tile
        border.color: Look.line

        ListView {
            id: view

            function move(by: int): void {
                const to = Math.max(0, Math.min(count - 1, currentIndex + by));
                if (count > 0) {
                    list.picked(list.shown[to].id);
                    currentIndex = to;
                    positionViewAtIndex(to, ListView.Contain);
                }
            }

            anchors { fill: parent; margins: 4 }
            clip: true
            model: list.shown
            activeFocusOnTab: true
            keyNavigationEnabled: false
            boundsBehavior: Flickable.StopAtBounds
            Keys.onDownPressed: move(1)
            Keys.onUpPressed: move(-1)
            Keys.onReturnPressed: list.accepted()
            Accessible.role: Accessible.List
            onHeightChanged: Qt.callLater(list.reveal)
            QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

            delegate: Item {
                id: row
                required property var modelData
                required property int index
                readonly property bool chosen: modelData.id === list.current

                width: ListView.view.width
                height: 40
                Accessible.role: Accessible.ListItem
                Accessible.name: modelData.name
                Accessible.selected: chosen
                Accessible.onPressAction: list.picked(modelData.id)

                Rectangle {
                    anchors { fill: parent; margins: 1; rightMargin: 12 }
                    radius: 5
                    color: row.chosen ? Qt.alpha(Look.text, 0.07) : hover.hovered ? Qt.alpha(Look.text, 0.045) : "transparent"
                    border.width: row.chosen && view.activeFocus ? 2 : 0
                    border.color: Look.text

                    Rectangle {
                        anchors { left: parent.left; verticalCenter: parent.verticalCenter }
                        visible: row.chosen
                        width: 3
                        height: 16
                        radius: 1.5
                        color: Look.accent
                    }
                    Words {
                        anchors { left: parent.left; right: parent.right; leftMargin: 14; rightMargin: 10; verticalCenter: parent.verticalCenter }
                        text: row.modelData.name
                        wrapMode: Text.NoWrap
                        elide: Text.ElideRight
                    }
                }
                HoverHandler {
                    id: hover
                }
                TapHandler {
                    onTapped: list.picked(row.modelData.id)
                }
            }
        }
        Words {
            anchors.centerIn: parent
            visible: list.shown.length === 0
            text: i18nc("@info", "Nothing has that name")
            dim: true
        }
    }
}
