import QtQuick
import org.merlos.setup

/** Some networks that are not there. */
NetworkList {
    property bool wireless: true
    property bool wifiOn: true
    property bool online: true

    model: ListModel {
        ListElement { ItemUniqueName: "Mirlo 5G"; ConnectionState: 2; ConnectionIcon: "network-wireless-100-locked"; SecurityType: 1; Uuid: "a"; DevicePath: "/d"; SpecificPath: "/1"; ConnectionPath: "/c" }
        ListElement { ItemUniqueName: "Torre del homenaje"; ConnectionState: 0; ConnectionIcon: "network-wireless-80-locked"; SecurityType: 1; Uuid: ""; DevicePath: "/d"; SpecificPath: "/2"; ConnectionPath: "" }
        ListElement { ItemUniqueName: "Biblioteca municipal"; ConnectionState: 0; ConnectionIcon: "network-wireless-60"; SecurityType: 0; Uuid: ""; DevicePath: "/d"; SpecificPath: "/3"; ConnectionPath: "" }
        ListElement { ItemUniqueName: "vecinos_2G"; ConnectionState: 0; ConnectionIcon: "network-wireless-40-locked"; SecurityType: 1; Uuid: ""; DevicePath: "/d"; SpecificPath: "/4"; ConnectionPath: "" }
    }
}
