import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** While everything is being prepared, and how it ended. It takes the whole card. */
Item {
    id: end

    readonly property bool working: Setup.state === "working"
    readonly property bool failed: Setup.state === "failed"
    readonly property var steps: ({
        system: i18nc("@info:progress", "Setting the language, the time and the name of the computer…"),
        account: i18nc("@info:progress", "Creating your account…"),
        look: i18nc("@info:progress", "Leaving the desktop to your liking…"),
        protection: i18nc("@info:progress", "Turning on the protections. This can take a few minutes…"),
    })
    readonly property var parts: ({
        system: i18nc("@info", "Part of the language, the time or the name of the computer could not be saved. You can set them in Settings."),
        avatar: i18nc("@info", "Your picture could not be saved. You can choose it again in Settings."),
        look: i18nc("@info", "The look could not be saved. You can choose it again in Settings."),
        protection: i18nc("@info", "The protections could not be turned on now. Security will open when you sign in, to finish it."),
    })

    onVisibleChanged: {
        if (visible) {
            button.forceActiveFocus();
        }
    }
    onWorkingChanged: button.forceActiveFocus()

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(620, parent.width - 80)
        spacing: 10

        Item {
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 10
            implicitWidth: end.working ? 156 : 280
            implicitHeight: end.working ? 156 : 280

            Portrait {
                anchors.centerIn: parent
                width: 132
                height: 132
                visible: end.working || end.failed
                source: Setup.avatar
            }
            Image {
                anchors.fill: parent
                visible: Setup.state === "done"
                source: "../art/ready.png"
                sourceSize: Qt.size(560, 560)
                fillMode: Image.PreserveAspectFit
            }
        }
        Words {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            strong: true
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 2.1
            text: end.failed ? i18nc("@title", "Your account could not be created")
                : end.working ? i18nc("@title", "Getting everything ready, %1", name.first)
                : i18nc("@title", "All ready, %1", name.first)
            Accessible.role: Accessible.Heading

            QtObject {
                id: name
                readonly property string first: Setup.fullName.trim().split(/\s+/)[0]
            }
        }
        Words {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            dim: true
            text: end.failed ? i18nc("@info", "Nothing has been lost: you can go back, change what is wrong and try again.")
                : end.working ? (end.steps[Setup.step] ?? "")
                : i18nc("@info", "Sign in with your password and start using MerlOS.")
        }
        Words {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            visible: end.failed && text.length > 0
            small: true
            color: Look.bad
            text: Setup.error
        }
        Repeater {
            model: Setup.state === "done" ? Setup.skipped : []
            Words {
                required property string modelData
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                small: true
                text: end.parts[modelData] ?? modelData
            }
        }
        QQC2.ProgressBar {
            Layout.fillWidth: true
            Layout.topMargin: 14
            Layout.leftMargin: 120
            Layout.rightMargin: 120
            visible: end.working
            indeterminate: true
        }
        QQC2.Button {
            id: button
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 14
            implicitWidth: 160
            implicitHeight: 38
            visible: !end.working
            highlighted: true
            text: end.failed ? i18nc("@action:button", "Go back") : i18nc("@action:button", "Start")
            onClicked: end.failed ? Setup.again() : Setup.leave()
            Keys.onReturnPressed: clicked()
        }
    }
}
