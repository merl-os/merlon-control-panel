pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.bluezqt as BluezQt
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.networkmanagement as PlasmaNM
import org.kde.plasma.private.batterymonitor as BatteryMonitor
import org.kde.plasma.private.brightnesscontrolplugin as Brightness
import org.kde.plasma.workspace.dbus as DBus

/** What opens from the button: switches, sliders and, instead of them, the list of networks. */
Item {
    id: root

    required property var widget
    required property SettingsLauncher settings
    property bool showsNetworks: false

    Layout.minimumWidth: 360
    Layout.preferredWidth: 360
    Layout.maximumWidth: 360
    Layout.minimumHeight: showsNetworks ? 420 : column.implicitHeight + 32
    Layout.preferredHeight: Layout.minimumHeight
    Layout.maximumHeight: Layout.minimumHeight
    focus: true
    Keys.onEscapePressed: {
        if (showsNetworks) {
            showsNetworks = false;
        } else {
            widget.expanded = false;
        }
    }

    function openSettings(page: string): void {
        settings.open(page);
        widget.expanded = false;
    }

    Connections {
        target: root.widget
        function onExpandedChanged(): void {
            root.showsNetworks = false;
        }
    }

    PlasmaNM.Handler {
        id: connector
    }
    PlasmaNM.EnabledConnections {
        id: enabledConnections
    }
    PlasmaNM.AvailableDevices {
        id: devices
    }
    PlasmaNM.WirelessStatus {
        id: wireless
    }
    BatteryMonitor.PowerProfilesControl {
        id: profiles
    }
    Brightness.ScreenBrightnessControl {
        id: screens
    }
    DBus.Properties {
        id: nightLight
        busType: DBus.BusType.Session
        service: "org.kde.KWin.NightLight"
        path: "/org/kde/KWin/NightLight"
        iface: "org.kde.KWin.NightLight"
    }

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        visible: !root.showsNetworks
        spacing: 16

        GridLayout {
            Layout.fillWidth: true
            columns: 3
            columnSpacing: 12
            rowSpacing: 12
            uniformCellWidths: true

            QuickTile {
                Layout.fillWidth: true
                readonly property bool wifi: devices.wirelessDeviceAvailable

                text: wifi ? wireless.wifiSSID || i18nc("@option:check", "Wi-Fi") : i18nc("@option:check wired network", "Ethernet")
                icon.name: wifi ? "network-wireless-symbolic" : "network-wired-symbolic"
                // Without a network the status has a text too, which says why.
                checked: wifi ? enabledConnections.wirelessEnabled : root.widget.network.connectionIcon.includes("activated")
                hasPage: true
                onClicked: {
                    if (wifi) {
                        connector.enableWireless(!enabledConnections.wirelessEnabled);
                    } else {
                        root.showsNetworks = true;
                    }
                }
                onPageRequested: root.showsNetworks = true
            }
            QuickTile {
                Layout.fillWidth: true
                visible: BluezQt.Manager.adapters.length > 0
                text: {
                    const connected = BluezQt.Manager.connectedDevices;
                    return connected.length === 1 ? connected[0].name : i18nc("@option:check", "Bluetooth");
                }
                icon.name: "network-bluetooth-symbolic"
                checked: BluezQt.Manager.bluetoothOperational
                hasPage: true
                onClicked: {
                    const on = !BluezQt.Manager.bluetoothOperational;
                    BluezQt.Manager.bluetoothBlocked = !on;
                    for (const adapter of BluezQt.Manager.adapters) {
                        adapter.powered = on;
                    }
                }
                onPageRequested: root.openSettings("kcm_bluetooth")
            }
            QuickTile {
                Layout.fillWidth: true
                visible: devices.wirelessDeviceAvailable || devices.modemDeviceAvailable
                text: i18nc("@option:check", "Airplane mode")
                icon.name: "network-flightmode-on-symbolic"
                checked: PlasmaNM.Configuration.airplaneModeEnabled
                onClicked: {
                    const on = !PlasmaNM.Configuration.airplaneModeEnabled;
                    connector.enableAirplaneMode(on);
                    PlasmaNM.Configuration.airplaneModeEnabled = on;
                }
            }
            QuickTile {
                Layout.fillWidth: true
                visible: profiles.profiles.includes("power-saver")
                text: i18nc("@option:check", "Energy saver")
                icon.name: "battery-profile-powersave-symbolic"
                checked: profiles.configuredProfile === "power-saver"
                onClicked: profiles.setProfile(checked ? "balanced" : "power-saver")
            }
            QuickTile {
                Layout.fillWidth: true
                readonly property bool configured: nightLight.properties.enabled ?? false

                visible: nightLight.properties.available ?? false
                text: i18nc("@option:check", "Night light")
                icon.name: "redshift-status-on-symbolic"
                checked: configured && !(nightLight.properties.inhibited ?? false)
                hasPage: true
                // Until it has been set up there is nothing to switch.
                onClicked: configured ? Brightness.NightLightInhibitor.toggleInhibition() : root.openSettings("kcm_nightlight")
                onPageRequested: root.openSettings("kcm_nightlight")
            }
            QuickTile {
                id: darkMode
                Layout.fillWidth: true
                text: i18nc("@option:check", "Dark mode")
                glyph: ContrastGlyph {
                    ink: darkMode.ink
                }
                checked: Brightness.DarkModeControl.darkMode
                onClicked: Brightness.DarkModeControl.darkMode = !Brightness.DarkModeControl.darkMode
            }
        }

        Repeater {
            model: screens.isBrightnessAvailable ? screens.displays : null

            SliderRow {
                required property string displayName
                required property string label
                required property int maxBrightness
                required property int brightness

                Layout.fillWidth: true
                name: i18nc("@label:slider %1 is a screen", "Brightness of %1", label)
                icon.name: "video-display-brightness-symbolic"
                // At zero some screens turn off.
                from: Math.ceil(maxBrightness / 100)
                to: maxBrightness
                value: brightness
                onMoved: value => screens.setBrightness(displayName, value)
            }
        }
        SliderRow {
            Layout.fillWidth: true
            visible: root.widget.sink !== null && root.widget.sink !== undefined
            name: i18nc("@label:slider", "Volume")
            icon.name: root.widget.symbolic(root.widget.volumeIcon)
            iconText: root.widget.sink?.muted ? i18nc("@action:button", "Unmute") : i18nc("@action:button", "Mute")
            to: 100
            value: root.widget.volume
            hasPage: true
            onMoved: value => {
                root.widget.sink.muted = value === 0;
                root.widget.sink.volume = Math.round(value / 100 * root.widget.fullVolume);
            }
            onIconClicked: root.widget.sink.muted = !root.widget.sink.muted
            onPageRequested: root.openSettings("kcm_pulseaudio")
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: -4
            Layout.bottomMargin: -4
            spacing: 8

            Kirigami.Icon {
                visible: root.widget.battery.hasInternalBatteries
                implicitWidth: 20
                implicitHeight: 20
                roundToIconSize: false
                source: root.widget.symbolic(root.widget.batteryIcon)
                isMask: true
                color: Kirigami.Theme.textColor
            }
            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: {
                    if (root.widget.battery.hasInternalBatteries) {
                        return i18nc("@info charge of the battery", "%1%", root.widget.battery.percent);
                    }
                    return root.widget.networkStatus.activeConnections.replace(/\n/g, " · ");
                }
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                opacity: 0.7
                elide: Text.ElideRight
            }
            FlatButton {
                icon.name: "configure-symbolic"
                text: i18nc("@action:button", "All settings")
                onClicked: root.openSettings("")
            }
        }
    }

    Loader {
        anchors.fill: parent
        anchors.margins: 8
        active: root.showsNetworks
        sourceComponent: Networks {
            handler: connector
            wifi: devices.wirelessDeviceAvailable
            onClosed: root.showsNetworks = false
            onSettingsRequested: root.openSettings("kcm_networkmanagement")
        }
    }
}
