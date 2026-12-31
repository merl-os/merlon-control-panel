import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** Before changing the firmware of a device, which should not be interrupted. */
PageDialog {
    id: root

    /** One of Updates.optionalItems. */
    property var update

    title: update?.name ?? ""
    acceptText: i18nc("@action:button", "Install")
    onAccepted: {
        close();
        Updates.installOptional(update.id);
    }

    Text {
        Layout.fillWidth: true
        text: i18nc("@info %1 are versions", "Firmware %1", root.update?.detail ?? "")
        textFormat: Text.PlainText
        font: Kirigami.Theme.defaultFont
        color: Kirigami.Theme.textColor
        wrapMode: Text.Wrap
    }
    Text {
        Layout.fillWidth: true
        visible: text.length > 0
        text: (root.update?.changes ?? []).join("\n")
        textFormat: Text.PlainText
        font: Kirigami.Theme.defaultFont
        color: Kirigami.Theme.textColor
        opacity: 0.85
        wrapMode: Text.Wrap
        maximumLineCount: 12
        elide: Text.ElideRight
    }
    Text {
        Layout.fillWidth: true
        text: i18nc("@info", "Keep the computer on and plugged in, and do not unplug the device, until it finishes.")
        font.family: Kirigami.Theme.defaultFont.family
        font.pointSize: Kirigami.Theme.defaultFont.pointSize
        font.weight: Font.DemiBold
        color: Kirigami.Theme.textColor
        wrapMode: Text.Wrap
    }
}
