import QtQuick
import QtQuick.Layouts

Page {
    id: page

    /** Once the person writes the user name, it is no longer guessed. */
    property bool ownUserName: false
    readonly property string userProblem: (Setup.language, Setup.userNameProblem(user.text))

    art: "account"
    title: i18nc("@title", "Who is going to use it?")
    detail: i18nc("@info", "This will be your account, and the one that manages the computer.")
    ready: full.text.trim().length > 0 && !userProblem && first.text.length > 0 && first.text === second.text
    spacing: 12

    function shown(): void {
        full.box.forceActiveFocus();
    }

    Field {
        id: full
        objectName: "fullName"
        focus: true
        label: i18nc("@label:textbox", "Your name")
        text: Setup.fullName
        onEdited: {
            Setup.fullName = text;
            if (!page.ownUserName) {
                Setup.userName = Setup.suggestUserName(text);
            }
        }
        onAccepted: user.box.forceActiveFocus()
    }
    Field {
        id: user
        objectName: "userName"
        label: i18nc("@label:textbox", "User name")
        note: i18nc("@info", "That of your personal folder. It cannot be changed later.")
        problem: page.userProblem
        text: Setup.userName
        onEdited: {
            page.ownUserName = text.length > 0;
            touched = true;
            Setup.userName = text;
        }
        onAccepted: first.box.forceActiveFocus()
    }
    Field {
        id: first
        objectName: "password"
        secret: true
        label: i18nc("@label:textbox", "Password")
        note: text.length > 0 && text.length < 8 ? i18nc("@info", "It is short: with 8 characters or more it is much harder to guess.") : ""
        text: Setup.password
        onEdited: Setup.password = text
        onAccepted: second.box.forceActiveFocus()
    }
    Field {
        id: second
        objectName: "repeated"
        secret: true
        label: i18nc("@label:textbox", "Repeat the password")
        problem: text === first.text ? "" : i18nc("@info", "The two passwords are not the same.")
        // While it is still right so far, nothing is wrong.
        onEdited: touched = !first.text.startsWith(text)
        onAccepted: {
            touched = true;
            if (page.ready) {
                page.next();
            }
        }
    }
    Item {
        Layout.fillHeight: true
    }
}
