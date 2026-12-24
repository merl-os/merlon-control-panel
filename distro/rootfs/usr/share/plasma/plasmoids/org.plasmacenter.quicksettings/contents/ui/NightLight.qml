import QtQuick
import org.kde.plasma.plasma5support as Plasma5Support
import org.kde.plasma.private.brightnesscontrolplugin as Brightness
import org.kde.plasma.workspace.dbus as DBus

/** The night light of KWin, which has no switch of its own: it is a setting. */
Item {
    id: root

    readonly property bool available: kwin.properties.available ?? false
    readonly property bool configured: kwin.properties.enabled ?? false
    readonly property bool on: configured && !(kwin.properties.inhibited ?? false)
    /** Warm all day, instead of only from sunset to sunrise. */
    readonly property bool constant: kwin.properties.mode === 0

    /**
     * Whoever presses it wants to see it now, also by day: it is switched on for good, and off the
     * same way. If the user prefers it to follow the sun, it is only suspended, so as not to lose that.
     */
    function toggle(): void {
        const write = "kwriteconfig6 --notify --file kwinrc --group NightColor --key";
        if (!configured) {
            commands.connectSource(`${write} Mode Constant && ${write} Active --type bool true`);
        } else if (constant && on) {
            commands.connectSource(`${write} Active --type bool false`);
        } else {
            Brightness.NightLightInhibitor.toggleInhibition();
        }
    }

    DBus.Properties {
        id: kwin
        busType: DBus.BusType.Session
        service: "org.kde.KWin.NightLight"
        path: "/org/kde/KWin/NightLight"
        iface: "org.kde.KWin.NightLight"
    }
    Plasma5Support.DataSource {
        id: commands
        engine: "executable"
        onNewData: source => disconnectSource(source)
    }
}
