import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/** A setting of ours: what it is and, at the end, the control that changes it. */
Card {
    id: root

    property string text
    property string description
    property string glyph
    default property alias control: place.data

    implicitHeight: Math.max(68, row.implicitHeight + 24)
    opacity: enabled ? 1 : 0.5

    RowLayout {
        id: row
        anchors.fill: parent
        spacing: 16

        Glyph {
            Layout.leftMargin: 16
            name: root.glyph
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: root.text
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                wrapMode: Text.Wrap
            }
            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: root.description
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
                wrapMode: Text.Wrap
            }
        }
        RowLayout {
            id: place
            Layout.rightMargin: 16
        }
    }
}
