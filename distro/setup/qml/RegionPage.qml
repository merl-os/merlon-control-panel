import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

Page {
    id: page

    art: "region"
    title: i18nc("@title", "Where are you?")
    detail: i18nc("@info", "The time and how dates, numbers and prices are written depend on it.")

    function shown(): void {
        list.begin();
    }

    ChoiceList {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        model: Setup.territories
        current: Setup.territory
        searchHint: i18nc("@info:placeholder", "Look for a country or region")
        onPicked: id => Setup.territory = id
        onAccepted: page.next()
    }
    RowLayout {
        Layout.fillWidth: true
        // Most countries only have one.
        visible: zones.count > 1
        spacing: 12

        Words {
            text: i18nc("@label:listbox", "Time zone")
        }
        QQC2.ComboBox {
            id: zones
            Layout.fillWidth: true
            model: Setup.timeZones
            textRole: "name"
            valueRole: "id"
            currentIndex: Setup.timeZones.findIndex(zone => zone.id === Setup.timeZone)
            Accessible.name: i18nc("@label:listbox", "Time zone")
            onActivated: Setup.timeZone = currentValue
        }
    }
}
