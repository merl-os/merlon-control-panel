import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

Page {
    id: page

    art: "keyboard"
    title: i18nc("@title", "Is this your keyboard?")
    detail: i18nc("@info", "Your password will be written with it: try the letters and symbols that you use.")

    function shown(): void {
        list.begin();
    }

    ChoiceList {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        model: Setup.keyboards
        current: Setup.keyboard
        searchHint: i18nc("@info:placeholder", "Look for a keyboard")
        onPicked: id => Setup.keyboard = id
        onAccepted: page.next()
    }
    QQC2.TextField {
        Layout.fillWidth: true
        implicitHeight: 36
        placeholderText: i18nc("@info:placeholder", "Write here to try it")
        onAccepted: page.next()
    }
}
