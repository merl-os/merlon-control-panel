import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.workspace.dbus as DBus

/** The end of the taskbar, after the clock: a thin line that hides all the windows, and brings them back. */
PlasmoidItem {
    id: root

    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical
    /** Together with the margin of the bar, which also counts for the clicks, some 16 px. */
    readonly property int thickness: 8
    /** Also when it was not from here: with Meta+D, or by opening a window, which ends it. */
    property bool showing: false

    function toggle(): void {
        DBus.SessionBus.asyncCall({
            service: "org.kde.KWin",
            path: "/KWin",
            iface: "org.kde.KWin",
            member: "showDesktop",
            arguments: [new DBus.bool(!showing)]
        });
    }

    preferredRepresentation: fullRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    Plasmoid.onActivated: toggle()
    toolTipMainText: showing ? i18nc("@info:tooltip", "Bring the windows back") : i18nc("@info:tooltip", "Show desktop")
    toolTipSubText: ""

    Layout.minimumWidth: vertical ? 0 : thickness
    Layout.maximumWidth: vertical ? Infinity : thickness
    Layout.minimumHeight: vertical ? thickness : 0
    Layout.maximumHeight: vertical ? thickness : Infinity

    DBus.SignalWatcher {
        busType: DBus.BusType.Session
        service: "org.kde.KWin"
        path: "/KWin"
        iface: "org.kde.KWin"
        function dbusshowingDesktopChanged(shown): void {
            root.showing = shown;
        }
    }
    DBus.DBusServiceWatcher {
        busType: DBus.BusType.Session
        watchedService: "org.kde.KWin"
        // KWin does not tell it when it starts again, and then the windows are there.
        onRegisteredChanged: root.showing = false
    }

    fullRepresentation: MouseArea {
        id: button

        hoverEnabled: true
        activeFocusOnTab: true
        onClicked: root.toggle()
        Accessible.name: root.toolTipMainText
        Accessible.role: Accessible.Button
        Accessible.onPressAction: root.toggle()
        Keys.onSpacePressed: root.toggle()
        Keys.onReturnPressed: root.toggle()

        PlasmaCore.ToolTipArea {
            anchors.fill: parent
            mainText: root.toolTipMainText
        }
        Rectangle {
            readonly property bool strong: button.containsMouse || button.activeFocus || root.showing

            anchors.centerIn: parent
            width: root.vertical ? 16 : 1
            height: root.vertical ? 1 : 16
            color: Kirigami.Theme.textColor
            // Always in sight, but no more than a hint until the mouse comes.
            opacity: strong ? 0.9 : 0.3

            Behavior on opacity {
                NumberAnimation {
                    duration: Kirigami.Units.shortDuration
                }
            }
        }
    }
}
