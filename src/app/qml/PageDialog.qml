import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** A question over the page, like those of the Settings of Windows 11: a title, what goes in it, and two buttons. */
QQC2.Popup {
    id: root

    property string title
    property string acceptText
    property bool acceptable: true
    default property alias body: content.data

    /** It does not close by itself: whoever uses it knows when. */
    signal accepted

    function accept() {
        if (acceptable) {
            accepted();
        }
    }

    parent: QQC2.Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(460, (parent?.width ?? 0) - 48)
    padding: 0
    modal: true
    focus: true
    // Not by clicking outside: what is typed would be lost.
    closePolicy: QQC2.Popup.CloseOnEscape

    // The sidebar can still be used.
    Connections {
        target: Navigator
        function onLocationChanged() {
            root.close();
        }
        function onQueryChanged() {
            root.close();
        }
    }

    QQC2.Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.3)

        Behavior on opacity {
            NumberAnimation { duration: Kirigami.Units.longDuration }
        }
    }

    background: Kirigami.ShadowedRectangle {
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        radius: 8
        color: Kirigami.Theme.backgroundColor
        border.width: 1
        border.color: Qt.alpha(Kirigami.Theme.textColor, 0.15)
        shadow.size: 32
        shadow.yOffset: 8
        shadow.color: Qt.rgba(0, 0, 0, 0.35)
    }

    contentItem: ColumnLayout {
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        spacing: 0
        Accessible.role: Accessible.Dialog
        Accessible.name: heading.text

        ColumnLayout {
            id: content
            Layout.fillWidth: true
            Layout.margins: 24
            spacing: 12

            Text {
                id: heading
                Layout.fillWidth: true
                text: root.title
                textFormat: Text.PlainText
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.5
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
                wrapMode: Text.Wrap
                Accessible.role: Accessible.Heading
            }
        }
        // The strip of the buttons, which share its width.
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: buttons.implicitHeight + 48
            color: Qt.alpha(Kirigami.Theme.textColor, 0.05)
            bottomLeftRadius: 8
            bottomRightRadius: 8

            RowLayout {
                id: buttons
                anchors.fill: parent
                anchors.margins: 24
                spacing: 8
                uniformCellSizes: true

                QQC2.Button {
                    objectName: "accept"
                    Layout.fillWidth: true
                    enabled: root.acceptable
                    text: root.acceptText
                    Accessible.defaultButton: true
                    onClicked: root.accept()
                }
                QQC2.Button {
                    objectName: "cancel"
                    Layout.fillWidth: true
                    text: i18nc("@action:button", "Cancel")
                    onClicked: root.close()
                }
            }
        }
    }
}
