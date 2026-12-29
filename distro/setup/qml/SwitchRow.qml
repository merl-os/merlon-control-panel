import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** Something that is turned on or off, what it does, and what else has to be said when it is on. */
Item {
    id: row

    property string title
    property string detail
    property string icon
    property bool on: false
    default property alias more: extra.data
    signal switched(bool on)

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + 24

    Tile {
        anchors.fill: parent
        hovered: hover.hovered
    }
    HoverHandler {
        id: hover
    }
    TapHandler {
        onTapped: row.switched(!row.on)
    }
    ColumnLayout {
        id: column
        anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: 12; leftMargin: 16; rightMargin: 14 }
        spacing: 8

        RowLayout {
            spacing: 14

            Kirigami.Icon {
                implicitWidth: 24
                implicitHeight: 24
                source: row.icon
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1

                Words {
                    Layout.fillWidth: true
                    text: row.title
                    Accessible.ignored: true
                }
                Words {
                    Layout.fillWidth: true
                    text: row.detail
                    small: true
                    dim: true
                    Accessible.ignored: true
                }
            }
            QQC2.Switch {
                id: toggle
                checked: row.on
                Accessible.name: row.title
                Accessible.description: row.detail
                onClicked: {
                    const on = checked;
                    checked = Qt.binding(() => row.on);
                    row.switched(on);
                }
            }
        }
        ColumnLayout {
            id: extra
            Layout.fillWidth: true
            Layout.leftMargin: 38
            visible: row.on && children.length > 0
            spacing: 6
        }
    }
}
