import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** The wireless networks in reach. It knows nothing of NetworkManager: Networks.qml tells it everything. */
Rectangle {
    id: list

    /** With the roles of the model of Plasma. */
    property alias model: view.model
    /** The values of ConnectionState. */
    property int activating: 1
    property int activated: 2
    /** Whether it can be opened with only a password: (security) => bool. */
    property var needsPassword: security => security > 0
    /** The one that is open to write its password. */
    property string opened
    property string problem
    signal join(var network, string password)

    radius: Look.radius
    color: Look.tile
    border.color: Look.line

    ListView {
        id: view
        anchors { fill: parent; margins: 4 }
        clip: true
        activeFocusOnTab: true
        keyNavigationEnabled: true
        boundsBehavior: Flickable.StopAtBounds
        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

        delegate: FocusScope {
            id: row
            required property var model
            readonly property string path: model.SpecificPath ?? ""
            readonly property int status: model.ConnectionState
            readonly property bool open: path.length > 0 && list.opened === path
            readonly property bool online: status === list.activated
            readonly property bool locked: list.needsPassword(model.SecurityType)

            function press(): void {
                if (online || status === list.activating) {
                    return;
                }
                list.problem = "";
                if (locked && !model.Uuid) {
                    list.opened = path;
                    secret.clear();
                    secret.forceActiveFocus();
                } else {
                    list.opened = "";
                    list.join(model, "");
                }
            }
            function send(): void {
                if (secret.text.length >= 8) {
                    list.join(model, secret.text);
                    list.opened = "";
                }
            }

            width: ListView.view.width
            height: column.implicitHeight + 16
            Accessible.role: Accessible.ListItem
            Accessible.name: model.ItemUniqueName
            Keys.onReturnPressed: press()

            Rectangle {
                anchors { fill: parent; margins: 1; rightMargin: 12 }
                radius: 5
                color: row.open ? Qt.alpha(Look.text, 0.06) : hover.hovered ? Qt.alpha(Look.text, 0.045) : "transparent"
                border.width: row.activeFocus && !row.open && view.activeFocus ? 2 : 0
                border.color: Look.text
            }
            HoverHandler {
                id: hover
            }
            TapHandler {
                onTapped: {
                    view.currentIndex = row.model.index;
                    row.press();
                }
            }
            ColumnLayout {
                id: column
                anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: 8; leftMargin: 14; rightMargin: 24 }
                spacing: 8

                RowLayout {
                    spacing: 12

                    Kirigami.Icon {
                        implicitWidth: 22
                        implicitHeight: 22
                        source: row.model.ConnectionIcon
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Words {
                            Layout.fillWidth: true
                            text: row.model.ItemUniqueName
                            wrapMode: Text.NoWrap
                            elide: Text.ElideRight
                        }
                        Words {
                            small: true
                            dim: true
                            text: row.online ? i18nc("@info status of a network", "Connected")
                                : row.status === list.activating ? i18nc("@info status of a network", "Connecting…")
                                : row.locked ? i18nc("@info status of a network", "Protected") : i18nc("@info status of a network", "Open")
                        }
                    }
                    QQC2.BusyIndicator {
                        implicitWidth: 22
                        implicitHeight: 22
                        visible: row.status === list.activating
                        running: visible
                    }
                    Kirigami.Icon {
                        implicitWidth: 18
                        implicitHeight: 18
                        visible: row.online
                        source: "checkmark"
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 34
                    Layout.bottomMargin: 4
                    visible: row.open
                    spacing: 8

                    Kirigami.PasswordField {
                        id: secret
                        Layout.fillWidth: true
                        placeholderText: i18nc("@info:placeholder", "Password of the network")
                        onAccepted: row.send()
                    }
                    QQC2.Button {
                        text: i18nc("@action:button", "Connect")
                        highlighted: true
                        enabled: secret.text.length >= 8
                        onClicked: row.send()
                    }
                }
            }
        }
    }
}
