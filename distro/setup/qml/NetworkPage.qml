import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Page {
    id: page

    /** What shows the networks; the screenshots put another one. */
    property url source: "Networks.qml"
    readonly property var networks: loader.item
    readonly property bool online: networks?.online ?? false

    art: "network"
    title: online ? i18nc("@title", "You are connected") : i18nc("@title", "Connect to the internet")
    detail: online ? i18nc("@info", "With the internet, the protections that you choose are downloaded now.")
        : i18nc("@info", "Without it you can go on as well: the protections that have to be downloaded are left for later.")
    nextText: online ? i18nc("@action:button", "Next") : i18nc("@action:button", "Continue without internet")

    function shown(): void {
        if (networks) {
            networks.forceActiveFocus();
        }
    }

    Loader {
        id: loader
        Layout.fillWidth: true
        Layout.fillHeight: true
        focus: true
        visible: status === Loader.Ready && item.wireless && item.wifiOn
        source: page.source
    }
    ColumnLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: !loader.visible
        spacing: 14

        Item {
            Layout.fillHeight: true
        }
        Kirigami.Icon {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 64
            implicitHeight: 64
            source: page.online ? "network-wired-activated" : "network-wired-disconnected"
        }
        Words {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: page.online ? i18nc("@info", "The cable is plugged in and working.")
                : page.networks?.wireless ? i18nc("@info", "The Wi-Fi of this computer is off.")
                : i18nc("@info", "This computer has no Wi-Fi. If you have a network cable, plug it in.")
        }
        QQC2.Button {
            Layout.alignment: Qt.AlignHCenter
            visible: Boolean(page.networks?.wireless) && !page.networks.wifiOn
            text: i18nc("@action:button", "Turn on the Wi-Fi")
            onClicked: page.networks.turnOn()
        }
        Item {
            Layout.fillHeight: true
        }
    }
}
