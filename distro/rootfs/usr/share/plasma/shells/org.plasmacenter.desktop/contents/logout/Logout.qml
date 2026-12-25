import QtCore
import QtQuick
import org.kde.plasma.plasma5support as Plasma5Support
import "file:///usr/share/plasma/shells/org.kde.plasma.desktop/contents/logout" as Plasma

/**
 * The screen of Ctrl+Alt+Del: that of Plasma, as it is, with the Task Manager before “Cancel”.
 *
 * It is put in from outside, looking for the buttons by name, so that Plasma can go on changing its
 * screen. If one day they are not there, the button is missing and nothing else.
 */
Plasma.Logout {
    id: screen

    // Once Plasma has put its buttons, which only one of the screens has at a time.
    Component.onCompleted: Qt.callLater(addTaskManager)

    function addTaskManager(): void {
        const cancel = find(screen, "cancelButton");
        const installed = StandardPaths.locate(StandardPaths.ApplicationsLocation, "taskmanager.desktop").toString() !== "";
        // Nor when it only asks to confirm a restart or a shutdown.
        if (!cancel || !installed || !showAllOptions) {
            return;
        }
        const row = cancel.parent;
        const previous = cancel.KeyNavigation.left;
        cancel.parent = null;
        const button = taskManager.createObject(row);
        cancel.parent = row;
        button.KeyNavigation.left = previous;
        button.KeyNavigation.right = cancel;
        cancel.KeyNavigation.left = button;
        if (previous) {
            previous.KeyNavigation.right = button;
        }
    }

    function find(item: Item, name: string): Item {
        if (item.objectName === name) {
            return item;
        }
        for (const child of item.children) {
            const found = find(child, name);
            if (found) {
                return found;
            }
        }
        return null;
    }

    Component {
        id: taskManager

        Plasma.LogoutButton {
            objectName: "taskManagerButton"
            icon.name: "speedometer"
            text: i18ndc("plasma_shell_org.plasmacenter.desktop", "@action:button", "&Task Manager")
            onClicked: launcher.connectSource(launcher.command)
        }
    }

    Plasma5Support.DataSource {
        id: launcher

        // As its shortcut does, so that it is KWin who opens it: a child of this process would be closed
        // along with this screen.
        readonly property string command: "gdbus call --session --dest org.kde.kglobalaccel --object-path /component/taskmanager_desktop --method org.kde.kglobalaccel.Component.invokeShortcut _launch"
            + " || kstart --application taskmanager"

        engine: "executable"
        onNewData: source => {
            disconnectSource(source);
            screen.cancelRequested();
        }
    }
}
