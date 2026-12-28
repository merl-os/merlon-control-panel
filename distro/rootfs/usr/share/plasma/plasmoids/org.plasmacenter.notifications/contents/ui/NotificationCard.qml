import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.notificationmanager as NotificationManager
import org.kde.plasma.components as PlasmaComponents

// The popups are not inside the widget, so their texts have to say where the translations are.

/** What a notification says and what can be done with it, over the desktop and in the list. */
Item {
    id: root

    /** Its row in a NotificationManager.Notifications. */
    required property var entry
    property bool hovered: false
    /** With the name of the application, which is not needed under that of a group. */
    property bool showsApplication: true
    property bool alwaysClosable: false
    property bool showsTime: false
    readonly property alias replying: reply.visible

    readonly property bool isJob: entry.type === NotificationManager.Notifications.JobType
    readonly property bool working: isJob && entry.jobState !== NotificationManager.Notifications.JobStateStopped
    readonly property bool paused: isJob && entry.jobState === NotificationManager.Notifications.JobStateSuspended
    readonly property string body: isJob ? entry.jobDetails?.text ?? "" : entry.body ?? ""
    readonly property bool hasLink: /<a\s/i.test(body)
    /** The address that it brings, attached or in its text. */
    readonly property string link: {
        if (isJob) {
            return "";
        }
        const attached = entry.urls?.[0]?.toString() ?? "";
        const written = hasLink ? /<a\s[^>]*href=["']([^"']+)/i.exec(body)?.[1] : address.exec(body)?.[0];
        return attached || plain(written ?? "");
    }
    /** Without the full stop or the bracket that may come after it. */
    readonly property var address: /https?:\/\/[^\s<>"']*[^\s<>"'.,;:!?)\]]/
    readonly property bool clickable: (entry.hasDefaultAction ?? false) || link !== "" || (!isJob && Toasts.windowOf(entry.desktopEntry) !== null)
    /** Some stay after their actions, to use another one. */
    readonly property int behavior: entry.resident ? NotificationManager.Notifications.None : NotificationManager.Notifications.Close

    /** The text comes as HTML, also its addresses. */
    function plain(address: string): string {
        return address.replace(/&amp;/g, "&");
    }

    signal closed
    signal opened
    signal actionChosen(string name)
    signal replied(string text)
    signal configured
    signal pauseChosen(bool pause)
    signal stopped

    implicitHeight: column.implicitHeight

    TapHandler {
        enabled: root.clickable
        onTapped: root.opened()
    }
    HoverHandler {
        cursorShape: root.clickable ? Qt.PointingHandCursor : Qt.ArrowCursor
    }

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            visible: root.showsApplication
            spacing: 8

            Kirigami.Icon {
                Layout.leftMargin: 8
                implicitWidth: 16
                implicitHeight: 16
                source: root.entry.applicationIconName || "preferences-desktop-notification-bell"
            }
            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: {
                    const name = root.entry.applicationName || i18ndc("plasma_applet_org.plasmacenter.notifications", "@info:status source of a notification", "System");
                    return root.entry.originName ? `${name} · ${root.entry.originName}` : name;
                }
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                elide: Text.ElideRight
            }
            PlasmaComponents.Label {
                visible: root.showsTime && !root.hovered
                Layout.rightMargin: 8
                text: when.text
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                opacity: 0.7
            }
            FlatButton {
                visible: (root.entry.configurable ?? false) && root.hovered
                icon.name: "configure-symbolic"
                text: root.entry.configureActionLabel || i18ndc("plasma_applet_org.plasmacenter.notifications", "@action:button", "Settings of these notifications")
                onClicked: root.configured()
            }
            FlatButton {
                visible: (root.alwaysClosable || root.hovered) && ((root.entry.closable ?? true) || !root.working)
                icon.name: "window-close-symbolic"
                text: i18ndc("plasma_applet_org.plasmacenter.notifications", "@action:button", "Close")
                onClicked: root.closed()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            Layout.bottomMargin: buttons.visible || reply.visible || progress.visible ? 0 : 8
            Layout.topMargin: root.showsApplication ? 0 : 8
            spacing: 12

            Kirigami.Icon {
                id: picture

                // A picture that comes with it, or an icon that is not just the application's again.
                readonly property var shown: {
                    const image = root.entry.image;
                    if (image !== undefined && image !== null && image !== "") {
                        return image;
                    }
                    const icon = root.entry.iconName ?? "";
                    return icon !== root.entry.applicationIconName ? icon : "";
                }

                Layout.alignment: Qt.AlignTop
                visible: valid && shown !== ""
                implicitWidth: 40
                implicitHeight: 40
                source: shown
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                spacing: 2

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    PlasmaComponents.Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: root.entry.summary ?? ""
                        textFormat: Text.PlainText
                        font.weight: Font.DemiBold
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                    PlasmaComponents.Label {
                        id: when
                        visible: root.showsTime && !root.showsApplication && !root.hovered
                        text: {
                            const date = root.entry.updated ?? root.entry.created;
                            if (!date) {
                                return "";
                            }
                            const today = new Date().toDateString() === date.toDateString();
                            return today ? date.toLocaleTimeString(Qt.locale(), Locale.ShortFormat) : date.toLocaleDateString(Qt.locale(), Locale.ShortFormat);
                        }
                        textFormat: Text.PlainText
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                    }
                    FlatButton {
                        Layout.preferredHeight: 18
                        visible: !root.showsApplication && root.hovered && (root.entry.closable ?? true)
                        icon.name: "window-close-symbolic"
                        text: i18ndc("plasma_applet_org.plasmacenter.notifications", "@action:button", "Close")
                        onClicked: root.closed()
                    }
                }
                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    // The notification service only lets basic formatting through.
                    text: root.isJob || root.hasLink ? root.body : root.body.replace(new RegExp(root.address, "g"), '<a href="$&">$&</a>')
                    textFormat: root.isJob ? Text.PlainText : Text.StyledText
                    linkColor: Kirigami.Theme.highlightColor
                    onLinkActivated: link => Qt.openUrlExternally(root.plain(link))
                    wrapMode: Text.Wrap
                    maximumLineCount: 4
                    elide: Text.ElideRight
                    opacity: 0.8
                }
            }
        }

        RowLayout {
            id: progress
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 4
            Layout.bottomMargin: buttons.visible ? 0 : 6
            visible: root.working
            spacing: 4

            PlasmaComponents.ProgressBar {
                Layout.fillWidth: true
                Layout.rightMargin: 8
                from: 0
                to: 100
                value: root.entry.percentage ?? 0
                indeterminate: visible && (root.entry.percentage ?? 0) < 1 && !root.paused
            }
            PlasmaComponents.Label {
                visible: (root.entry.percentage ?? 0) > 0
                text: i18ndc("plasma_applet_org.plasmacenter.notifications", "@info progress of a task", "%1%", root.entry.percentage ?? 0)
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                opacity: 0.7
            }
            FlatButton {
                visible: root.entry.suspendable ?? false
                icon.name: root.paused ? "media-playback-start-symbolic" : "media-playback-pause-symbolic"
                text: root.paused ? i18ndc("plasma_applet_org.plasmacenter.notifications", "@action:button a task", "Resume") : i18ndc("plasma_applet_org.plasmacenter.notifications", "@action:button a task", "Pause")
                onClicked: root.pauseChosen(!root.paused)
            }
            FlatButton {
                visible: root.entry.killable ?? false
                icon.name: "media-playback-stop-symbolic"
                text: i18ndc("plasma_applet_org.plasmacenter.notifications", "@action:button a task", "Cancel")
                onClicked: root.stopped()
            }
        }

        RowLayout {
            id: buttons

            readonly property var names: root.entry.actionNames ?? []
            readonly property var labels: root.entry.actionLabels ?? []

            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            Layout.bottomMargin: 8
            visible: !reply.visible && (names.length > 0 || (root.entry.hasReplyAction ?? false))
            uniformCellSizes: true
            spacing: 8

            TextButton {
                Layout.fillWidth: true
                visible: root.entry.hasReplyAction ?? false
                text: root.entry.replyActionLabel || i18ndc("plasma_applet_org.plasmacenter.notifications", "@action:button", "Reply")
                onClicked: {
                    reply.visible = true;
                    field.forceActiveFocus();
                }
            }
            Repeater {
                model: buttons.names

                TextButton {
                    required property int index
                    required property string modelData

                    Layout.fillWidth: true
                    text: buttons.labels[index] ?? modelData
                    onClicked: root.actionChosen(modelData)
                }
            }
        }
        RowLayout {
            id: reply

            function send(): void {
                if (field.text.length > 0) {
                    root.replied(field.text);
                    visible = false;
                }
            }

            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            Layout.bottomMargin: 8
            visible: false
            spacing: 8

            PlasmaComponents.TextField {
                id: field
                Layout.fillWidth: true
                placeholderText: root.entry.replyPlaceholderText || i18ndc("plasma_applet_org.plasmacenter.notifications", "@info:placeholder", "Write a reply…")
                onAccepted: reply.send()
                Keys.onEscapePressed: reply.visible = false
            }
            TextButton {
                primary: true
                enabled: field.text.length > 0
                text: root.entry.replySubmitButtonText || i18ndc("plasma_applet_org.plasmacenter.notifications", "@action:button a reply", "Send")
                onClicked: reply.send()
            }
        }
    }
}
