pragma Singleton

import QtQuick
import org.kde.notificationmanager as NotificationManager
import org.kde.plasma.plasmoid
import org.kde.taskmanager as TaskManager

/**
 * The notifications that appear over the desktop, stacked from the corner above the taskbar.
 * There is only one of these however many widgets there are, so that none is shown twice.
 */
QtObject {
    id: root

    /** Widgets on screen: the first one says in which. */
    property list<PlasmoidItem> widgets
    readonly property PlasmoidItem widget: widgets[0] ?? null
    readonly property rect screen: widget?.Plasmoid.containment?.availableScreenRect ?? Qt.rect(0, 0, 0, 0)
    readonly property rect wholeScreen: widget?.Plasmoid.containment?.screenGeometry ?? Qt.rect(0, 0, 0, 0)
    readonly property int margin: 12

    property bool inhibited: false
    /** The widget whose list is on screen. */
    readonly property PlasmoidItem open: widgets.find(widget => widget?.expanded) ?? null

    onOpenChanged: Qt.callLater(place)

    readonly property NotificationManager.Settings settings: NotificationManager.Settings {
        onNotificationsInhibitedUntilChanged: root.updateInhibited()
        onNotificationsInhibitedByApplicationChanged: root.updateInhibited()
        onScreensMirroredChanged: root.updateInhibited()
        onFullscreenFocusedChanged: root.updateInhibited()
        onSettingsChanged: root.updateInhibited()
    }

    readonly property NotificationManager.Notifications model: NotificationManager.Notifications {
        limit: root.widget ? Math.max(1, Math.floor(root.screen.height / 150)) : 0
        showExpired: false
        showDismissed: false
        showAddedDuringInhibition: false
        showJobs: root.settings.jobsInNotifications
        sortMode: NotificationManager.Notifications.SortByTypeAndUrgency
        sortOrder: Qt.AscendingOrder
        groupMode: NotificationManager.Notifications.GroupDisabled
        blacklistedDesktopEntries: root.settings.popupBlacklistedApplications
        blacklistedNotifyRcNames: root.settings.popupBlacklistedServices
        whitelistedDesktopEntries: root.inhibited ? root.settings.doNotDisturbPopupWhitelistedApplications : []
        whitelistedNotifyRcNames: root.inhibited ? root.settings.doNotDisturbPopupWhitelistedServices : []
        urgencies: {
            let shown = 0;
            if (!root.inhibited || root.settings.criticalPopupsInDoNotDisturbMode) {
                shown |= NotificationManager.Notifications.CriticalUrgency;
            }
            if (!root.inhibited) {
                shown |= NotificationManager.Notifications.NormalUrgency;
                if (root.settings.lowPriorityPopups) {
                    shown |= NotificationManager.Notifications.LowUrgency;
                }
            }
            return shown;
        }
    }

    readonly property TaskManager.TasksModel windows: TaskManager.TasksModel {
        groupMode: TaskManager.TasksModel.GroupDisabled
    }

    readonly property Instantiator toasts: Instantiator {
        model: root.model
        delegate: Toast {}
        onObjectAdded: (index, toast) => {
            if (!root.inhibited) {
                root.model.playSoundHint(root.model.index(index, 0));
            }
            if (root.open) {
                Qt.callLater(root.clear);
            }
            root.place();
        }
        onObjectRemoved: Qt.callLater(root.place)
    }

    // "Do not disturb" may have an end.
    readonly property Timer clock: Timer {
        interval: 30000
        repeat: true
        running: !isNaN(root.settings.notificationsInhibitedUntil?.getTime() ?? NaN)
        onTriggered: root.updateInhibited()
    }

    readonly property Binding tellServer: Binding {
        target: NotificationManager.Server
        property: "inhibited"
        value: root.inhibited
        restoreMode: Binding.RestoreNone
    }

    onScreenChanged: Qt.callLater(place)
    Component.onCompleted: updateInhibited()

    function adopt(item: PlasmoidItem): void {
        widgets.push(item);
    }

    function forget(item: PlasmoidItem): void {
        widgets = widgets.filter(widget => widget && widget !== item);
    }

    function updateInhibited(): void {
        const until = settings.notificationsInhibitedUntil?.getTime() ?? NaN;
        inhibited = (!isNaN(until) && until > Date.now()) || settings.notificationsInhibitedByApplication
            || (settings.inhibitNotificationsWhenScreensMirrored && settings.screensMirrored)
            || (settings.inhibitNotificationsWhenFullscreen && settings.fullscreenFocused);
    }

    function toggleInhibited(): void {
        if (inhibited) {
            settings.notificationsInhibitedUntil = undefined;
            settings.revokeApplicationInhibitions();
            // Until the next time that they change.
            settings.screensMirrored = false;
            settings.fullscreenFocused = false;
        } else {
            const until = new Date();
            until.setFullYear(until.getFullYear() + 1);
            settings.notificationsInhibitedUntil = until;
        }
        settings.save();
        updateInhibited();
    }

    /** Whether the notification stays in the list of the ones that arrived: it depends on the settings of its application. */
    function isKept(index: var): bool {
        const Roles = NotificationManager.Notifications;
        const history = widget.history;
        const entry = model.data(index, Roles.DesktopEntryRole);
        const service = model.data(index, Roles.NotifyRcNameRole);
        if (!(history.urgencies & model.data(index, Roles.UrgencyRole))) {
            return false;
        }
        if (!entry && !service) {
            return !history.blacklistedDesktopEntries.includes("@other");
        }
        return !history.blacklistedDesktopEntries.includes(entry) && !history.blacklistedNotifyRcNames.includes(service);
    }

    /** The window that was used last of an application, or null. */
    function windowOf(application: string): var {
        const Roles = TaskManager.AbstractTasksModel;
        const name = id => (id ?? "").replace(/\.desktop$/, "");
        let found = null;
        let latest = -1;
        for (let row = 0; name(application) && row < windows.count; ++row) {
            const index = windows.makeModelIndex(row);
            const used = windows.data(index, Roles.LastActivated)?.getTime() ?? 0;
            if (windows.data(index, Roles.IsWindow) && name(windows.data(index, Roles.AppId)) === name(application) && used > latest) {
                found = index;
                latest = used;
            }
        }
        return found;
    }

    /**
     * What a click on a notification does: its action or, without one, the address that it brings or the window of
     * its application. Plasma takes the action away when the notification expires or its program is closed.
     */
    function openCard(list: var, index: var, card: NotificationCard): void {
        if (card.entry.hasDefaultAction) {
            list.invokeDefaultAction(index, card.behavior);
            return;
        }
        const stays = card.entry.resident;
        if (card.link) {
            Qt.openUrlExternally(card.link);
        } else {
            windows.requestActivate(windowOf(card.entry.desktopEntry));
        }
        if (!stays) {
            list.close(index);
        }
    }

    /** Takes away those that are already in the list. */
    function clear(): void {
        for (let row = model.count - 1; row >= 0; --row) {
            if (isKept(model.index(row, 0))) {
                model.expire(model.index(row, 0));
            }
        }
        place();
    }

    /** Newest at the bottom, unless the user chose the top of the screen in the settings. */
    function place(): void {
        const position = settings.popupPosition;
        const Settings = NotificationManager.Settings;
        const top = position === Settings.TopLeft || position === Settings.TopCenter || position === Settings.TopRight;
        const left = position === Settings.TopLeft || position === Settings.BottomLeft;
        const center = position === Settings.TopCenter || position === Settings.BottomCenter;
        // Beside the list, if it is open.
        const aside = open?.fullRepresentationItem ? open.fullRepresentationItem.width + 3 * margin : 0;
        const area = Qt.rect(wholeScreen.x + screen.x, wholeScreen.y + screen.y, screen.width, screen.height);
        let y = top ? area.y + margin : area.y + area.height - margin;

        for (let i = 0; i < toasts.count; ++i) {
            const toast = toasts.objectAt(i) as Toast;
            if (!toast) {
                continue;
            }
            toast.x = left ? area.x + margin : center ? area.x + (area.width - toast.width) / 2 : area.x + area.width - margin - aside - toast.width;
            toast.y = top ? y : y - toast.height;
            y += (top ? 1 : -1) * (toast.height + margin);
            toast.visible = true;
        }
        settle.restart();
    }

    // The compositor moves a window when it draws itself again, and one that is still does not.
    readonly property Timer settle: Timer {
        interval: 50
        onTriggered: {
            for (let i = 0; i < root.toasts.count; ++i) {
                (root.toasts.objectAt(i) as Toast)?.update();
            }
        }
    }
}
