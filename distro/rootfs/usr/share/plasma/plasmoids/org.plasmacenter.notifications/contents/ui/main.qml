import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.notificationmanager as NotificationManager
import org.kde.plasma.clock as PlasmaClock
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

/** Time over date at the end of the taskbar; it opens the notifications and a calendar. */
PlasmoidItem {
    id: root

    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical
    readonly property int unread: history.unreadNotificationsCount
    readonly property alias now: clock.dateTime

    /** What arrived, whether or not it was shown when it did. */
    readonly property NotificationManager.Notifications history: NotificationManager.Notifications {
        showExpired: true
        showDismissed: true
        showJobs: Toasts.settings.jobsInNotifications
        sortMode: NotificationManager.Notifications.SortByTypeAndUrgency
        groupMode: NotificationManager.Notifications.GroupApplicationsFlat
        groupLimit: 2
        expandUnread: true
        blacklistedDesktopEntries: Toasts.settings.historyBlacklistedApplications
        blacklistedNotifyRcNames: Toasts.settings.historyBlacklistedServices
        urgencies: {
            const always = NotificationManager.Notifications.CriticalUrgency | NotificationManager.Notifications.NormalUrgency;
            return Toasts.settings.lowPriorityHistory ? always | NotificationManager.Notifications.LowUrgency : always;
        }
    }

    PlasmaClock.Clock {
        id: clock
    }
    SettingsLauncher {
        id: settings
    }

    Component.onCompleted: Toasts.adopt(root)
    Component.onDestruction: Toasts.forget(root)
    onExpandedChanged: () => {
        // Everything has been seen, both when it opens and what arrives while it is open.
        history.lastRead = undefined;
        if (expanded) {
            Toasts.clear();
        } else {
            history.collapseAllGroups();
        }
    }

    toolTipMainText: now.toLocaleDateString(Qt.locale(), Locale.LongFormat)
    toolTipSubText: {
        if (Toasts.inhibited) {
            return i18nc("@info:tooltip", "Do not disturb is on");
        }
        return unread > 0 ? i18ncp("@info:tooltip", "%1 new notification", "%1 new notifications", unread) : i18nc("@info:tooltip", "No new notifications");
    }
    switchWidth: Kirigami.Units.gridUnit * 12
    switchHeight: Kirigami.Units.gridUnit * 12

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Do Not Disturb")
            icon.name: "notifications-disabled"
            checkable: true
            checked: Toasts.inhibited
            onTriggered: Toasts.toggleInhibited()
        },
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Adjust Date and Time…")
            icon.name: "preferences-system-time"
            onTriggered: settings.open("kcm_clock")
        },
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Notification Settings…")
            icon.name: "preferences-desktop-notification-bell"
            onTriggered: settings.open("kcm_notifications")
        }
    ]

    compactRepresentation: MouseArea {
        id: button

        Layout.minimumWidth: root.vertical ? 0 : row.implicitWidth + 20
        Layout.maximumWidth: root.vertical ? Infinity : Layout.minimumWidth
        Layout.minimumHeight: root.vertical ? row.implicitHeight + 12 : 0
        hoverEnabled: true
        activeFocusOnTab: true
        onClicked: root.expanded = !root.expanded
        Accessible.name: Plasmoid.title
        Accessible.description: root.toolTipSubText
        Accessible.role: Accessible.Button
        Keys.onSpacePressed: root.expanded = !root.expanded
        Keys.onReturnPressed: root.expanded = !root.expanded

        // The same highlight as the buttons of the task manager.
        KSvg.FrameSvgItem {
            anchors.fill: parent
            visible: button.containsMouse || root.expanded
            imagePath: "widgets/tasks"
            prefix: "hover"
        }
        GridLayout {
            id: row
            anchors.centerIn: parent
            flow: root.vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
            columnSpacing: 10
            rowSpacing: 4

            ColumnLayout {
                spacing: 0

                PlasmaComponents.Label {
                    Layout.alignment: root.vertical ? Qt.AlignHCenter : Qt.AlignRight
                    text: root.now.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
                    textFormat: Text.PlainText
                    font.pointSize: 9
                }
                PlasmaComponents.Label {
                    Layout.alignment: root.vertical ? Qt.AlignHCenter : Qt.AlignRight
                    text: root.vertical ? Qt.formatDate(root.now, "d/M") : root.now.toLocaleDateString(Qt.locale(), Locale.ShortFormat)
                    textFormat: Text.PlainText
                    font.pointSize: 9
                }
            }
            Kirigami.Icon {
                Layout.alignment: Qt.AlignCenter
                visible: Toasts.inhibited || root.unread === 0
                implicitWidth: Plasmoid.configuration.iconSize
                implicitHeight: Plasmoid.configuration.iconSize
                roundToIconSize: false
                source: Toasts.inhibited ? "notifications-disabled-symbolic" : "notification-inactive-symbolic"
                isMask: true
                color: Kirigami.Theme.textColor
            }
            Rectangle {
                Layout.alignment: Qt.AlignCenter
                visible: !Toasts.inhibited && root.unread > 0
                implicitWidth: Math.max(implicitHeight, count.implicitWidth + 10)
                implicitHeight: Plasmoid.configuration.iconSize
                radius: height / 2
                color: Kirigami.Theme.highlightColor

                PlasmaComponents.Label {
                    id: count
                    anchors.centerIn: parent
                    text: root.unread > 99 ? "99+" : root.unread
                    textFormat: Text.PlainText
                    font.pixelSize: Math.round(Plasmoid.configuration.iconSize * 0.55)
                    color: Kirigami.Theme.highlightedTextColor
                }
            }
        }
    }

    fullRepresentation: Center {
        widget: root
    }
}
