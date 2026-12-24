import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/** A row that opens a settings module. */
T.AbstractButton {
    id: root

    property string description
    /** Name of our own icon; without one, icon.name is used. */
    property string glyph
    /** What it does: by default, go to another page. */
    property string actionGlyph: "chevron_right"

    implicitHeight: Math.max(68, row.implicitHeight + 24)
    hoverEnabled: true
    focusPolicy: Qt.StrongFocus
    Accessible.description: description
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    background: Card {
        hovered: root.hovered
        pressed: root.down
        border.color: root.visualFocus ? Kirigami.Theme.focusColor : Qt.alpha(ink, 0.08)
    }

    contentItem: RowLayout {
        id: row
        spacing: 16

        Glyph {
            Layout.leftMargin: 16
            name: root.glyph
            fallbackIcon: root.icon.name
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: root.text
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: root.description
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
                elide: Text.ElideRight
            }
        }
        Glyph {
            Layout.rightMargin: 14
            implicitWidth: 20
            implicitHeight: 20
            opacity: 0.8
            name: root.actionGlyph
        }
    }
}
