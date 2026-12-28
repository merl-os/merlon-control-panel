import QtQuick
import org.kde.notificationmanager as NotificationManager
import org.kde.plasma.core as PlasmaCore

/** A notification over the desktop. */
PlasmaCore.Dialog {
    id: root

    required property int index
    required property var model

    readonly property alias card: card
    readonly property bool critical: model.urgency === NotificationManager.Notifications.CriticalUrgency
    readonly property bool working: model.type === NotificationManager.Notifications.JobType && model.jobState !== NotificationManager.Notifications.JobStateStopped
    /** 0 if it stays until it is closed. */
    readonly property int timeout: {
        if (critical || (working && Toasts.settings.permanentJobPopups)) {
            return 0;
        }
        return model.timeout === -1 || model.timeout === undefined ? Toasts.settings.popupTimeout : model.timeout;
    }

    function at(): var {
        return Toasts.model.index(index, 0);
    }

    location: PlasmaCore.Types.Floating
    type: critical ? PlasmaCore.Dialog.CriticalNotification : PlasmaCore.Dialog.Notification
    // Only when there is something to type in.
    flags: card.replying ? 0 : Qt.WindowDoesNotAcceptFocus
    visible: false
    onHeightChanged: Qt.callLater(Toasts.place)
    onWidthChanged: Qt.callLater(Toasts.place)

    mainItem: Item {
        width: 348
        height: card.implicitHeight + 8

        HoverHandler {
            id: hover
        }
        Timer {
            interval: Math.max(root.timeout, 1)
            running: root.visible && root.timeout > 0 && !hover.hovered && !card.replying
            onTriggered: Toasts.model.expire(root.at())
        }
        NotificationCard {
            id: card
            anchors.fill: parent
            anchors.margins: 4
            entry: root.model
            hovered: hover.hovered
            alwaysClosable: true
            onClosed: Toasts.model.close(root.at())
            onOpened: Toasts.openCard(Toasts.model, root.at(), card)
            onActionChosen: name => Toasts.model.invokeAction(root.at(), name, card.behavior)
            onReplied: text => Toasts.model.reply(root.at(), text, card.behavior)
            onConfigured: Toasts.model.configure(root.at())
            onPauseChosen: pause => pause ? Toasts.model.suspendJob(root.at()) : Toasts.model.resumeJob(root.at())
            onStopped: Toasts.model.killJob(root.at())
        }
    }
}
