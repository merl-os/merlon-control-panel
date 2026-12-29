import QtQuick
import QtQuick.Layouts

Page {
    id: page

    art: "computer"
    title: i18nc("@title", "Give your computer a name")
    detail: i18nc("@info", "You will see it with this name from your other devices, for example when sharing files.")
    ready: Setup.isHostName(name.text)

    function shown(): void {
        name.box.forceActiveFocus();
        name.box.selectAll();
    }

    Field {
        id: name
        focus: true
        label: i18nc("@label:textbox", "Name of the computer")
        note: i18nc("@info", "Up to 63 letters, numbers and hyphens, without spaces.")
        problem: page.ready ? "" : i18nc("@info", "Use only letters without accents, numbers and hyphens, and do not start or end with a hyphen.")
        text: Setup.hostName
        onEdited: {
            touched = true;
            Setup.hostName = text;
        }
        onAccepted: {
            if (page.ready) {
                page.next();
            }
        }
    }
    Item {
        Layout.fillHeight: true
    }
}
