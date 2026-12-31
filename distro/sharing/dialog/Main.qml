pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Window
import org.kde.kirigami as Kirigami
import org.plasmacenter.sharing

/** Who can open a folder from other computers, and with what name, like the "Network access" of Windows. */
QQC2.ApplicationWindow {
    id: window

    /** What is chosen, until it is saved: account, or "*" → "read" or "write". */
    property var chosen: ({})
    property bool started: false
    /** There is something to show: until then it only has the header and the buttons. */
    readonly property bool ready: Folder.loaded || Folder.error.length > 0
    readonly property real wanted: Math.round(Math.min(Math.max(content.implicitHeight, ready ? 0 : 420), Screen.desktopAvailableHeight * 0.9))
    readonly property bool editable: Folder.loaded && Folder.refusal.length === 0 && !Folder.busy
    readonly property bool everyone: chosen["*"] !== undefined
    readonly property bool dirty: !Folder.shared || nameField.text !== Folder.name || JSON.stringify(sorted(chosen)) !== JSON.stringify(sorted(Folder.access))
    readonly property string nameProblem: Folder.loaded ? Folder.nameProblem(nameField.text) : ""
    /** Those with access whose password is not known yet. */
    readonly property var waiting: Folder.people.filter(person => person.state === "waiting" && !person.me && hasAccess(person))
    readonly property var withoutPassword: Folder.people.filter(person => person.state === "nopassword" && hasAccess(person))
    readonly property bool meWaiting: Folder.shared && Folder.people.some(person => person.me && person.state === "waiting")

    function hasAccess(person) {
        return person.me || everyone || chosen[person.name] !== undefined
            || Folder.groups.some(group => chosen["@" + group.name] !== undefined && group.members.includes(person.name));
    }
    function sorted(access) {
        return Object.keys(access).sort().map(account => [account, access[account]]);
    }
    function choose(account, access) {
        const next = Object.assign({}, chosen);
        if (access.length === 0) {
            delete next[account];
        } else {
            next[account] = access;
        }
        chosen = next;
    }
    function names(people) {
        return people.map(person => person.fullName).join(", ");
    }
    function save() {
        if (editable && dirty && nameProblem.length === 0) {
            Folder.share(nameField.text, chosen);
        }
    }

    title: i18nc("@title:window", "Share on the network")
    width: 480
    height: wanted
    minimumWidth: 400
    minimumHeight: Math.min(wanted, 420)
    flags: Qt.Dialog
    color: Kirigami.Theme.backgroundColor
    // It opens with its final size: the first time the service takes a while to start, and KWin may not let it grow later.
    visible: ready || patience.late

    Timer {
        id: patience
        property bool late: false
        interval: 1500
        running: true
        onTriggered: late = true
    }
    Shortcut {
        sequence: "Esc"
        onActivated: window.close()
    }
    Connections {
        target: Folder
        // What is being chosen is not lost when the network or a password changes.
        function onChanged(): void {
            if (Folder.loaded && !window.started) {
                window.started = true;
                window.chosen = Folder.access;
                nameField.text = Folder.name;
                nameField.selectAll();
            }
        }
        function onSaved(): void {
            nameField.text = nameField.text.trim();
        }
        function onRemoved(): void {
            window.close();
        }
    }

    ColumnLayout {
        id: content
        anchors.fill: parent
        spacing: 0

        QQC2.ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: form.implicitHeight + 48
            contentWidth: availableWidth

            ColumnLayout {
                id: form
                x: 24
                y: 24
                width: scroll.availableWidth - 48
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14

                    Kirigami.Icon {
                        source: Folder.shared ? "folder-network" : "folder"
                        implicitWidth: 40
                        implicitHeight: 40
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        Text {
                            Layout.fillWidth: true
                            text: Folder.title
                            textFormat: Text.PlainText
                            font.family: Kirigami.Theme.defaultFont.family
                            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.35
                            font.weight: Font.DemiBold
                            color: Kirigami.Theme.textColor
                            elide: Text.ElideRight
                            Accessible.role: Accessible.Heading
                        }
                        Text {
                            objectName: "status"
                            Layout.fillWidth: true
                            text: !Folder.loaded ? "" : Folder.shared ? i18nc("@info:status", "Shared") : i18nc("@info:status", "Not shared")
                            font: Kirigami.Theme.defaultFont
                            color: Kirigami.Theme.textColor
                            opacity: 0.7
                        }
                    }
                }
                QQC2.BusyIndicator {
                    objectName: "loading"
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 60
                    visible: !window.ready
                    running: visible
                }
                Kirigami.InlineMessage {
                    objectName: "problem"
                    Layout.fillWidth: true
                    visible: text.length > 0
                    type: Kirigami.MessageType.Error
                    text: Folder.error.length > 0 ? Folder.error : Folder.refusal
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    visible: Folder.loaded && Folder.refusal.length === 0
                    spacing: 12

                    Label {
                        text: i18nc("@label:textbox", "Name that other computers see")
                        font.weight: Font.DemiBold
                    }
                    QQC2.TextField {
                        id: nameField
                        objectName: "name"
                        Layout.fillWidth: true
                        Layout.topMargin: -6
                        enabled: window.editable
                        maximumLength: 80
                        Accessible.name: i18nc("@label:textbox", "Name that other computers see")
                        onAccepted: window.save()
                    }
                    Label {
                        objectName: "nameProblem"
                        visible: window.started && text.length > 0
                        text: window.nameProblem
                        color: Kirigami.Theme.negativeTextColor
                    }

                    Label {
                        Layout.topMargin: 8
                        text: i18nc("@title:group", "Who can open it")
                        font.weight: Font.DemiBold
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.topMargin: -6
                        spacing: 6

                        Repeater {
                            model: Folder.people

                            PersonRow {
                                required property var modelData
                                account: modelData.name
                                text: modelData.me ? i18nc("@label the user, in a list of people", "%1 (you)", modelData.fullName) : modelData.fullName
                                icon: "user-identity"
                                owner: modelData.me
                            }
                        }
                        Repeater {
                            model: Folder.groups

                            PersonRow {
                                required property var modelData
                                account: "@" + modelData.name
                                text: i18nc("@label in a list of people", "Group %1", modelData.name)
                                icon: "system-users"
                            }
                        }
                        PersonRow {
                            visible: Folder.people.length > 1 || window.everyone
                            account: "*"
                            text: i18nc("@label in a list of people", "Everyone with an account on this computer")
                            icon: "system-users"
                        }
                    }
                    Label {
                        text: i18nc("@info", "From the other computer they sign in with the same user name and password as here.")
                        opacity: 0.7
                    }
                    Kirigami.InlineMessage {
                        objectName: "waiting"
                        Layout.fillWidth: true
                        visible: window.waiting.length > 0 || window.meWaiting
                        type: Kirigami.MessageType.Information
                        text: window.waiting.length > 0
                            ? i18nc("@info %1 is one or more people", "Before it works for %1, they have to sign in or unlock the screen once on this computer with their password.", window.names(window.waiting))
                            : i18nc("@info", "Before you can open it from another computer, lock the screen of this one and unlock it with your password.")
                    }
                    Kirigami.InlineMessage {
                        objectName: "withoutPassword"
                        Layout.fillWidth: true
                        visible: window.withoutPassword.length > 0
                        type: Kirigami.MessageType.Warning
                        text: i18nc("@info %1 is one or more people", "Without a password on this computer, it cannot be opened from another one: %1", window.names(window.withoutPassword))
                    }

                    Label {
                        Layout.topMargin: 8
                        visible: Folder.networks.length > 0
                        text: i18nc("@title:group", "From which networks")
                        font.weight: Font.DemiBold
                    }
                    Repeater {
                        model: Folder.networks

                        RowLayout {
                            id: network
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.topMargin: -6
                            spacing: 10

                            Label {
                                text: network.modelData.name
                                textFormat: Text.PlainText
                            }
                            QQC2.Switch {
                                objectName: "network"
                                // Before sharing the first folder there is nothing to allow yet.
                                visible: Folder.shared
                                enabled: !Folder.busy && network.modelData.id.length > 0
                                checked: network.modelData.allowed
                                Accessible.name: network.modelData.name
                                onToggled: Folder.allowNetwork(network.modelData.id, checked)
                            }
                        }
                    }
                    Label {
                        text: Folder.networks.length === 0 ? i18nc("@info", "This computer is not connected to any network now.")
                            : i18nc("@info", "In any other network, such as that of a café, your shared folders cannot be seen.")
                        opacity: 0.7
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.topMargin: 8
                        visible: Folder.shared
                        implicitHeight: addresses.implicitHeight + 24
                        radius: 6
                        color: Qt.alpha(Kirigami.Theme.textColor, 0.05)

                        ColumnLayout {
                            id: addresses
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 6

                            AddressRow {
                                text: i18nc("@label where to write an address", "In Windows")
                                address: Folder.windowsAddress
                            }
                            AddressRow {
                                text: i18nc("@label where to write an address", "In Linux and macOS")
                                address: Folder.address
                            }
                        }
                    }
                }
            }
        }

        // The strip of the buttons, which share its width.
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: buttons.implicitHeight + 32
            color: Qt.alpha(Kirigami.Theme.textColor, 0.05)

            RowLayout {
                id: buttons
                anchors.fill: parent
                anchors.margins: 16
                spacing: 8
                uniformCellSizes: true

                QQC2.Button {
                    objectName: "accept"
                    Layout.fillWidth: true
                    highlighted: enabled
                    enabled: window.editable && window.dirty && window.nameProblem.length === 0
                    text: Folder.shared ? i18nc("@action:button", "Save") : i18nc("@action:button", "Share")
                    onClicked: window.save()
                }
                QQC2.Button {
                    objectName: "remove"
                    Layout.fillWidth: true
                    visible: Folder.shared
                    enabled: !Folder.busy
                    text: i18nc("@action:button", "Stop sharing")
                    onClicked: Folder.unshare()
                }
                QQC2.Button {
                    objectName: "close"
                    Layout.fillWidth: true
                    text: Folder.shared ? i18nc("@action:button", "Close") : i18nc("@action:button", "Cancel")
                    onClicked: window.close()
                }
            }
        }
    }

    component Label: Text {
        Layout.fillWidth: true
        font: Kirigami.Theme.defaultFont
        color: Kirigami.Theme.textColor
        wrapMode: Text.Wrap
    }

    component PersonRow: RowLayout {
        id: row

        property string account
        property string text
        property string icon
        property bool owner: false

        Layout.fillWidth: true
        spacing: 10

        Kirigami.Icon {
            source: row.icon
            implicitWidth: 22
            implicitHeight: 22
        }
        Label {
            text: row.text
            textFormat: Text.PlainText
        }
        Label {
            Layout.fillWidth: false
            visible: row.owner
            text: i18nc("@label who shares the folder", "Owner")
            opacity: 0.7
        }
        QQC2.ComboBox {
            objectName: "access-" + row.account
            Layout.preferredWidth: 170
            visible: !row.owner
            enabled: window.editable
            textRole: "text"
            valueRole: "value"
            model: [
                { value: "", text: row.account !== "*" && window.everyone ? i18nc("@item:inlistbox access", "Like everyone") : i18nc("@item:inlistbox access", "No access") },
                { value: "read", text: i18nc("@item:inlistbox access", "Can view") },
                { value: "write", text: i18nc("@item:inlistbox access", "Can view and edit") }
            ]
            currentIndex: ["", "read", "write"].indexOf(window.chosen[row.account] ?? "")
            Accessible.name: row.text
            onActivated: window.choose(row.account, currentValue)
        }
    }

    component AddressRow: RowLayout {
        id: addressRow

        property string text
        property string address

        spacing: 10

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            Label {
                text: addressRow.text
                font: Kirigami.Theme.smallFont
                opacity: 0.7
            }
            Label {
                text: addressRow.address
                textFormat: Text.PlainText
                wrapMode: Text.WrapAnywhere
            }
        }
        QQC2.ToolButton {
            icon.name: "edit-copy"
            display: QQC2.AbstractButton.IconOnly
            text: i18nc("@action:button", "Copy the address")
            QQC2.ToolTip.text: text
            QQC2.ToolTip.visible: hovered
            onClicked: Folder.copy(addressRow.address)
        }
    }
}
