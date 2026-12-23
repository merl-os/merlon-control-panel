import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** Asks for another name for the computer, like the "Rename your PC" of Windows 11. */
QQC2.Popup {
    id: root

    property string error
    readonly property bool valid: HostName.isValid(field.text)
    readonly property bool acceptable: valid && field.text !== HostName.name && !HostName.busy

    function accept() {
        if (acceptable) {
            error = "";
            HostName.rename(field.text);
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

    onAboutToShow: {
        error = "";
        field.text = HostName.name;
        field.selectAll();
        field.forceActiveFocus();
    }

    Connections {
        target: HostName
        function onFinished(error) {
            root.error = error;
            if (error.length === 0) {
                root.close();
            } else {
                // It lost the focus when it was disabled.
                field.forceActiveFocus();
            }
        }
    }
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
            Layout.fillWidth: true
            Layout.margins: 24
            spacing: 12

            Text {
                id: heading
                Layout.fillWidth: true
                text: i18nc("@title:window", "Rename this computer")
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.5
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
                wrapMode: Text.Wrap
                Accessible.role: Accessible.Heading
            }
            Text {
                id: rules

                readonly property bool broken: field.text.length > 0 && !root.valid

                Layout.fillWidth: true
                text: i18nc("@info", "You can use letters without accents, numbers and, except at the ends, hyphens. There has to be at least one letter.")
                font: Kirigami.Theme.defaultFont
                color: broken ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor
                wrapMode: Text.Wrap
            }
            Text {
                Layout.fillWidth: true
                text: i18nc("@info", "Current name: %1", HostName.name)
                textFormat: Text.PlainText
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                wrapMode: Text.Wrap
            }
            QQC2.TextField {
                id: field
                objectName: "name"
                Layout.fillWidth: true
                enabled: !HostName.busy
                maximumLength: 64
                inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                Accessible.name: i18nc("@label:textbox", "New name")
                Accessible.description: rules.text
                onAccepted: root.accept()
            }
            Text {
                Layout.fillWidth: true
                text: i18nc("@info", "Apps that are already open may show the old name until they are restarted.")
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
                wrapMode: Text.Wrap
            }
            Kirigami.InlineMessage {
                Layout.fillWidth: true
                visible: root.error.length > 0
                type: Kirigami.MessageType.Error
                text: root.error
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
                    text: i18nc("@action:button changes the name of the computer", "Rename")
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
