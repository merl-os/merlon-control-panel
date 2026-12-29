import QtQuick
import QtQuick.Layouts

Page {
    id: page

    art: "language"
    title: i18nc("@title", "Hello! Which language do you speak?")
    detail: i18nc("@info", "MerlOS and its applications will use it.")

    function shown(): void {
        list.begin();
    }

    ChoiceList {
        id: list
        objectName: "languages"
        Layout.fillWidth: true
        Layout.fillHeight: true
        model: Setup.languages
        current: Setup.language
        searchHint: i18nc("@info:placeholder", "Look for a language")
        onPicked: id => Setup.language = id
        onAccepted: page.next()
    }
}
