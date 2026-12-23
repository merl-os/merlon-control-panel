import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.networkmanagement as PlasmaNM

/** Networks within reach, to connect to them. */
ColumnLayout {
    id: root

    required property var handler
    required property bool wifi

    signal closed
    signal settingsRequested

    spacing: 4
    Component.onCompleted: {
        if (wifi) {
            handler.requestScan();
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.preferredHeight: 36
        spacing: 4

        FlatButton {
            icon.name: "go-previous-symbolic"
            text: i18nc("@action:button", "Back")
            onClicked: root.closed()
        }
        PlasmaComponents.Label {
            Layout.fillWidth: true
            text: root.wifi ? i18nc("@title", "Wi-Fi") : i18nc("@title", "Networks")
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
        }
        FlatButton {
            visible: root.wifi
            enabled: !root.handler.scanning
            icon.name: "view-refresh-symbolic"
            text: i18nc("@action:button", "Look for networks again")
            onClicked: root.handler.requestScan()
        }
    }
    PlasmaComponents.ScrollView {
        Layout.fillWidth: true
        Layout.fillHeight: true
        PlasmaComponents.ScrollBar.horizontal.policy: PlasmaComponents.ScrollBar.AlwaysOff

        ListView {
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: PlasmaNM.AppletProxyModel {
                sourceModel: PlasmaNM.NetworkModel {}
            }
            delegate: NetworkRow {
                width: ListView.view.width
                handler: root.handler
            }
        }
    }
    TextButton {
        Layout.fillWidth: true
        text: i18nc("@action:button", "More network settings")
        onClicked: root.settingsRequested()
    }
}
