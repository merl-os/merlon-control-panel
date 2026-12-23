import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/** A row that shows a list of lines below when it is clicked. */
T.AbstractButton {
    id: root

    property string description
    property string glyph
    property string status
    property list<string> details

    checkable: details.length > 0
    implicitHeight: topPadding + implicitContentHeight + bottomPadding
    topPadding: 12
    bottomPadding: 12
    hoverEnabled: checkable
    focusPolicy: checkable ? Qt.StrongFocus : Qt.NoFocus
    Accessible.description: description
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    background: Card {
        hovered: root.hovered
        pressed: root.down
        border.color: root.visualFocus ? Kirigami.Theme.focusColor : Qt.alpha(ink, 0.08)
    }

    contentItem: ColumnLayout {
        spacing: 10

        RowLayout {
            Layout.minimumHeight: 44
            spacing: 18

            Glyph {
                // Those of the apps are a bit larger, around the same center.
                Layout.leftMargin: ours ? 18 : 14
                Layout.rightMargin: ours ? 0 : -4
                implicitWidth: ours ? 20 : 28
                implicitHeight: implicitWidth
                name: root.glyph
                fallbackIcon: root.icon.name
                fallback: "application-x-executable"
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
            Text {
                Layout.rightMargin: root.checkable ? 0 : 18
                visible: text.length > 0
                text: root.status
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
            }
            Glyph {
                Layout.rightMargin: 16
                implicitWidth: 16
                implicitHeight: 16
                visible: root.checkable
                opacity: 0.8
                name: "chevron_down"
                rotation: root.checked ? 180 : 0

                Behavior on rotation {
                    NumberAnimation { duration: Kirigami.Units.shortDuration }
                }
            }
        }
        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 56
            Layout.rightMargin: 18
            visible: root.checked
            text: root.details.join("\n")
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            lineHeight: 1.25
            font: Kirigami.Theme.smallFont
            color: Kirigami.Theme.textColor
            opacity: 0.85
        }
    }
}
