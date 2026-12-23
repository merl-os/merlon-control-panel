import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.notificationmanager as NotificationManager
import org.kde.plasma.components as PlasmaComponents

/** What opens from the clock: the notifications that arrived and, below, the calendar. */
Item {
    id: root

    required property var widget
    readonly property var history: widget.history

    Layout.minimumWidth: 320
    Layout.preferredWidth: 380
    Layout.minimumHeight: 420
    Layout.preferredHeight: Math.min(760, Screen.desktopAvailableHeight - 60)
    focus: true
    Keys.onEscapePressed: widget.expanded = false

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.preferredHeight: 40
            spacing: 4

            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: i18nc("@title", "Notifications")
                textFormat: Text.PlainText
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                Accessible.role: Accessible.Heading
            }
            FlatButton {
                checkable: true
                checked: Toasts.inhibited
                icon.name: checked ? "notifications-disabled-symbolic" : "notification-inactive-symbolic"
                ink: checked ? Kirigami.Theme.highlightColor : Kirigami.Theme.textColor
                text: checked ? i18nc("@action:button", "Turn off do not disturb") : i18nc("@action:button", "Do not disturb")
                onClicked: Toasts.toggleInhibited()
            }
            TextButton {
                visible: list.count > 0
                text: i18nc("@action:button all the notifications", "Clear all")
                onClicked: {
                    root.history.clear(NotificationManager.Notifications.ClearExpired);
                    if (root.history.count === 0) {
                        root.widget.expanded = false;
                    }
                }
            }
        }
        PlasmaComponents.Label {
            Layout.fillWidth: true
            Layout.leftMargin: 8
            Layout.bottomMargin: 8
            visible: Toasts.inhibited
            text: {
                const reasons = Toasts.settings.notificationInhibitionApplications ?? [];
                return reasons.length > 0 ? i18nc("@info", "Do not disturb is on because of %1", reasons.join(", ")) : i18nc("@info", "Do not disturb is on: notifications only arrive here");
            }
            textFormat: Text.PlainText
            font: Kirigami.Theme.smallFont
            opacity: 0.7
            wrapMode: Text.Wrap
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            PlasmaComponents.Label {
                anchors.centerIn: parent
                visible: list.count === 0
                text: i18nc("@info", "No new notifications")
                textFormat: Text.PlainText
                opacity: 0.7
            }
            PlasmaComponents.ScrollView {
                anchors.fill: parent
                PlasmaComponents.ScrollBar.horizontal.policy: PlasmaComponents.ScrollBar.AlwaysOff

                ListView {
                    id: list
                    clip: true
                    spacing: 4
                    model: root.history
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Item {
                        id: row

                        required property int index
                        required property var model
                        readonly property bool isGroup: model.isGroup ?? false
                        readonly property int hiddenOnes: isGroup ? model.groupChildrenCount - model.expandedGroupChildrenCount : 0

                        function at(): var {
                            return root.history.index(index, 0);
                        }

                        width: ListView.view.width
                        height: isGroup ? 32 : card.implicitHeight + 8

                        HoverHandler {
                            id: hover
                        }

                        // The name of the application over its notifications.
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 4
                            visible: row.isGroup
                            spacing: 8

                            Kirigami.Icon {
                                implicitWidth: 16
                                implicitHeight: 16
                                source: row.model.applicationIconName || "preferences-desktop-notification-bell"
                            }
                            PlasmaComponents.Label {
                                Layout.fillWidth: true
                                text: row.model.applicationName ?? ""
                                textFormat: Text.PlainText
                                font: Kirigami.Theme.smallFont
                                elide: Text.ElideRight
                            }
                            PlasmaComponents.Label {
                                visible: row.hiddenOnes > 0
                                text: i18nc("@info number of notifications that are not shown", "+%1", row.hiddenOnes)
                                textFormat: Text.PlainText
                                font: Kirigami.Theme.smallFont
                                opacity: 0.7
                            }
                            FlatButton {
                                visible: row.hiddenOnes > 0 || (row.model.isGroupExpanded ?? false)
                                icon.name: row.model.isGroupExpanded ? "arrow-up-symbolic" : "arrow-down-symbolic"
                                text: row.model.isGroupExpanded ? i18nc("@action:button", "Show less") : i18nc("@action:button", "Show all")
                                onClicked: row.model.isGroupExpanded = !row.model.isGroupExpanded
                            }
                            FlatButton {
                                visible: hover.hovered
                                icon.name: "window-close-symbolic"
                                text: i18nc("@action:button", "Clear these notifications")
                                onClicked: root.history.close(row.at())
                            }
                        }

                        Rectangle {
                            anchors.fill: parent
                            visible: !row.isGroup
                            radius: 6
                            color: Qt.alpha(Kirigami.Theme.textColor, hover.hovered ? 0.09 : 0.055)
                            border.width: 1
                            border.color: Qt.alpha(Kirigami.Theme.textColor, 0.07)
                        }
                        NotificationCard {
                            id: card
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 4
                            visible: !row.isGroup
                            entry: row.model
                            hovered: hover.hovered
                            showsApplication: !(row.model.isInGroup ?? false)
                            showsTime: true
                            onClosed: root.history.close(row.at())
                            onOpened: {
                                root.history.invokeDefaultAction(row.at(), card.behavior);
                                root.widget.expanded = false;
                            }
                            onActionChosen: name => {
                                root.history.invokeAction(row.at(), name, card.behavior);
                                root.widget.expanded = false;
                            }
                            onReplied: text => root.history.reply(row.at(), text, card.behavior)
                            onConfigured: {
                                root.history.configure(row.at());
                                root.widget.expanded = false;
                            }
                            onPauseChosen: pause => pause ? root.history.suspendJob(row.at()) : root.history.resumeJob(row.at())
                            onStopped: root.history.killJob(row.at())
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 8
            Layout.leftMargin: -8
            Layout.rightMargin: -8
            implicitHeight: 1
            color: Qt.alpha(Kirigami.Theme.textColor, 0.1)
        }
        MonthCalendar {
            Layout.fillWidth: true
            Layout.topMargin: 4
            today: root.widget.now
            active: root.widget.expanded
        }
    }
}
