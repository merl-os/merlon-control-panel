pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.bluezqt as BluezQt
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.networkmanagement as PlasmaNM
import org.kde.plasma.private.batterymonitor as BatteryMonitor
import org.kde.plasma.private.brightnesscontrolplugin as Brightness

/**
 * What opens from the button: switches, sliders and, instead of them, the networks, the
 * Bluetooth devices or those of sound.
 */
Item {
    id: root

    required property var widget
    required property SettingsLauncher settings
    /** What is shown instead of the switches, if anything. */
    property Component page: null
    /** Bluetooth has just been switched on, and is not ready yet. */
    property bool bluetoothStarting: false
    /** A page grows with what it lists up to this, and then it scrolls. */
    readonly property int tallestPage: Math.floor(Screen.height * 0.4)

    Layout.minimumWidth: 360
    Layout.preferredWidth: 360
    Layout.maximumWidth: 360
    Layout.minimumHeight: page ? Math.max(420, Math.min(tallestPage, (pageLoader.item?.wantedHeight ?? 0) + 16)) : column.implicitHeight + 32
    Layout.preferredHeight: Layout.minimumHeight
    Layout.maximumHeight: Layout.minimumHeight
    focus: true
    Keys.onEscapePressed: {
        if (page) {
            page = null;
        } else {
            widget.expanded = false;
        }
    }

    function openSettings(page: string): void {
        settings.open(page);
        widget.expanded = false;
    }

    function setBluetooth(on: bool): void {
        BluezQt.Manager.bluetoothBlocked = !on;
        for (const adapter of BluezQt.Manager.adapters) {
            adapter.powered = on;
        }
        bluetoothStarting = on;
    }

    Connections {
        target: root.widget
        function onExpandedChanged(): void {
            root.page = null;
        }
    }
    Timer {
        running: root.bluetoothStarting
        interval: 6000
        onTriggered: root.bluetoothStarting = false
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
    NightLight {
        id: nightLight
    }

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        visible: !root.page
        spacing: 16

        GridLayout {
            Layout.fillWidth: true
            columns: 3
            columnSpacing: 12
            rowSpacing: 12
            uniformCellWidths: true

            QuickTile {
                id: networkTile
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
                        root.page = networksPage;
                    }
                }
                onPageRequested: root.page = networksPage
                onSettingsRequested: root.openSettings("kcm_networkmanagement")
            }
            QuickTile {
                id: bluetoothTile
                Layout.fillWidth: true
                // Some adapters disappear while they are blocked.
                visible: BluezQt.Manager.bluetoothBlocked || BluezQt.Manager.adapters.length > 0
                text: {
                    const connected = BluezQt.Manager.connectedDevices;
                    return connected.length === 1 ? connected[0].name : i18nc("@option:check", "Bluetooth");
                }
                icon.name: "network-bluetooth-symbolic"
                checked: BluezQt.Manager.bluetoothOperational
                hasPage: true
                onClicked: {
                    const on = !BluezQt.Manager.bluetoothOperational;
                    root.setBluetooth(on);
                    // Whoever switches it on wants to connect something.
                    if (on) {
                        root.page = devicesPage;
                    }
                }
                onPageRequested: root.page = devicesPage
                onSettingsRequested: root.openSettings("kcm_bluetooth")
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
                id: energyTile
                Layout.fillWidth: true
                visible: profiles.profiles.includes("power-saver")
                text: i18nc("@option:check", "Energy saver")
                icon.name: "battery-profile-powersave-symbolic"
                // Not the configured one, which is empty until someone chooses it in the settings.
                checked: profiles.activeProfile === "power-saver"
                onClicked: profiles.setProfile(checked ? "balanced" : "power-saver")
                onSettingsRequested: root.openSettings("kcm_powerdevilprofilesconfig")
            }
            QuickTile {
                id: nightTile
                Layout.fillWidth: true
                visible: nightLight.available
                text: i18nc("@option:check", "Night light")
                icon.name: "redshift-status-on-symbolic"
                checked: nightLight.on
                onClicked: nightLight.toggle()
                onSettingsRequested: root.openSettings("kcm_nightlight")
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
            onPageRequested: root.page = soundPage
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

    Component {
        id: networksPage
        Networks {
            handler: connector
            wifi: devices.wirelessDeviceAvailable
            onClosed: root.page = null
            onSettingsRequested: root.openSettings("kcm_networkmanagement")
        }
    }
    Component {
        id: devicesPage
        Devices {
            starting: root.bluetoothStarting
            onClosed: root.page = null
            onSwitchOnRequested: root.setBluetooth(true)
            onPairingStarted: root.widget.expanded = false
            onSettingsRequested: root.openSettings("kcm_bluetooth")
        }
    }
    Component {
        id: soundPage
        Sound {
            onClosed: root.page = null
            onSettingsRequested: root.openSettings("kcm_pulseaudio")
        }
    }
    Loader {
        id: pageLoader
        anchors.fill: parent
        anchors.margins: 8
        sourceComponent: root.page
    }
}
