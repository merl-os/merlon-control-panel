import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core
import org.plasmacenter.skin

/** Table of "label, value" with a button to copy it, as in the About page of Windows 11. */
Card {
    id: root

    property string title
    property string iconName
    property var specs: []

    implicitHeight: column.implicitHeight + 32

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        anchors.leftMargin: 18
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 18

            Kirigami.Icon {
                implicitWidth: 24
                implicitHeight: 24
                source: root.iconName
            }
            Text {
                Layout.fillWidth: true
                text: root.title
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
                elide: Text.ElideRight
                Accessible.role: Accessible.Heading
            }
            QQC2.Button {
                text: i18nc("@action:button copies the specifications", "Copy")
                icon.name: "edit-copy-symbolic"
                onClicked: SystemInfo.copy(root.specs.map(spec => `${spec.label}: ${spec.value}`).join("\n"))
            }
        }
        GridLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 42
            columns: 2
            columnSpacing: 28
            rowSpacing: 8

            Repeater {
                // Two cells for each row.
                model: root.specs.length * 2


                TextEdit {
                    required property int index
                    readonly property bool isLabel: index % 2 === 0
                    readonly property var spec: root.specs[Math.floor(index / 2)]

                    Layout.fillWidth: !isLabel
                    Layout.alignment: Qt.AlignTop
                    Layout.maximumWidth: isLabel ? root.width * 0.4 : -1
                    readOnly: true
                    selectByMouse: !isLabel
                    activeFocusOnPress: selectByMouse
                    text: isLabel ? spec.label : spec.value
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    font: Kirigami.Theme.defaultFont
                    color: Kirigami.Theme.textColor
                    selectionColor: Kirigami.Theme.highlightColor
                    selectedTextColor: Kirigami.Theme.highlightedTextColor
                    opacity: isLabel ? 0.7 : 1
                }
            }
        }
    }
}
