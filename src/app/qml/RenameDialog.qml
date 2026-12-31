import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** Asks for another name for the computer, like the "Rename your PC" of Windows 11. */
PageDialog {
    id: root

    property string error
    readonly property bool valid: HostName.isValid(field.text)

    title: i18nc("@title:window", "Rename this computer")
    acceptText: i18nc("@action:button changes the name of the computer", "Rename")
    acceptable: valid && field.text !== HostName.name && !HostName.busy

    onAccepted: {
        error = "";
        HostName.rename(field.text);
    }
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
