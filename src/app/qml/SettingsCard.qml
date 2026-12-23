import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/** A row that opens a settings module. */
T.AbstractButton {
    id: root

    property string description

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
        spacing: 18

        Kirigami.Icon {
            Layout.leftMargin: 18
            implicitWidth: 24
            implicitHeight: 24
            source: root.icon.name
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
        Kirigami.Icon {
            Layout.rightMargin: 18
            implicitWidth: 16
            implicitHeight: 16
            opacity: 0.7
            source: "go-next-symbolic"
        }
    }
}
