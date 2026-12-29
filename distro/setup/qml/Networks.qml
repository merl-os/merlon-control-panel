import QtQuick
import org.kde.plasma.networkmanagement as PlasmaNM

/** What the network is like, from NetworkManager. In its own file: without that part of Plasma, the rest still opens. */
NetworkList {
    id: networks

    readonly property bool wireless: devices.wirelessDeviceAvailable
    readonly property bool wifiOn: enabledConnections.wirelessEnabled
    /** Any network, also a cable. */
    readonly property bool online: status.activeConnections.length > 0 && icon.connected

    activating: PlasmaNM.Enums.Activating
    activated: PlasmaNM.Enums.Activated
    needsPassword: security => [PlasmaNM.Enums.StaticWep, PlasmaNM.Enums.WpaPsk, PlasmaNM.Enums.Wpa2Psk, PlasmaNM.Enums.SAE].includes(security)
    model: PlasmaNM.MobileProxyModel {
        showSavedMode: false
        sourceModel: PlasmaNM.NetworkModel {}
    }
    onJoin: (network, password) => {
        if (network.Uuid) {
            handler.activateConnection(network.ConnectionPath, network.DevicePath, network.SpecificPath);
        } else {
            handler.addAndActivateConnection(network.DevicePath, network.SpecificPath, password);
        }
    }

    function turnOn(): void {
        handler.enableWireless(true);
    }

    PlasmaNM.Handler {
        id: handler
    }
    PlasmaNM.AvailableDevices {
        id: devices
    }
    PlasmaNM.EnabledConnections {
        id: enabledConnections
    }
    PlasmaNM.NetworkStatus {
        id: status
    }
    PlasmaNM.ConnectionIcon {
        id: icon
        readonly property bool connected: !connecting && !String(connectionIcon).includes("disconnected") && !String(connectionIcon).includes("unavailable")
    }
    Timer {
        interval: 10200
        repeat: true
        running: networks.visible && networks.wifiOn
        triggeredOnStart: true
        onTriggered: handler.requestScan()
    }
}
