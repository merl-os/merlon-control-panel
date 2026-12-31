import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.merlos.shutdown.types

/** The whole screen: what does not let the session end. In the other screens, only its colour. */
Rectangle {
    id: page

    required property Shutdown shutdown
    /** Whether it is the screen with the list. */
    property bool main: true
    readonly property int pending: shutdown.apps.count + shutdown.inhibitors.count
    readonly property color accent: Kirigami.Theme.highlightColor

    // That of the user, dark enough to write on it in white whatever it is.
    color: Qt.hsla(Math.max(0, accent.hslHue), Math.min(0.7, accent.hslSaturation), 0.2, 1)

    Component.onCompleted: cancel.forceActiveFocus()
    Keys.onEscapePressed: shutdown.cancel()
    focus: true

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(860, page.width - 64)
        height: Math.min(implicitHeight, page.height - 64)
        visible: page.main
        spacing: 0

        Text {
            objectName: "heading"
            Layout.fillWidth: true
            text: {
                const apps = page.shutdown.apps.count;
                if (page.shutdown.leaving || page.pending === 0) {
                    switch (page.shutdown.action) {
                    case Shutdown.Restart: return i18nc("@title", "Restarting");
                    case Shutdown.ShutDown: return i18nc("@title", "Shutting down");
                    default: return i18nc("@title", "Signing out");
                    }
                }
                if (apps === 0) {
                    return page.shutdown.action === Shutdown.Restart ? i18nc("@title", "The system is not ready to restart")
                                                                     : i18nc("@title", "The system is not ready to shut down");
                }
                switch (page.shutdown.action) {
                case Shutdown.Restart: return i18ncp("@title", "Closing %1 application and restarting", "Closing %1 applications and restarting", apps);
                case Shutdown.ShutDown: return i18ncp("@title", "Closing %1 application and shutting down", "Closing %1 applications and shutting down", apps);
                default: return i18ncp("@title", "Closing %1 application and signing out", "Closing %1 applications and signing out", apps);
                }
            }
            color: "white"
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            font.family: Kirigami.Theme.defaultFont.family
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 2.2
            font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            Layout.topMargin: 8
            visible: page.pending > 0 && !page.shutdown.leaving
            text: page.shutdown.apps.count > 0 ? i18ncp("@info", "This application does not let it end. Save your work or close it, and it goes on by itself.",
                                                                "These applications do not let it end. Save your work or close them one by one: when none is left, it goes on by itself.",
                                                                page.shutdown.apps.count)
                                               : i18nc("@info", "When it finishes, it goes on by itself.")
            color: Qt.rgba(1, 1, 1, 0.85)
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            font.family: Kirigami.Theme.defaultFont.family
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
        }
        Flickable {
            id: scroller
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 28
            Layout.preferredHeight: list.implicitHeight
            visible: !page.shutdown.leaving
            contentHeight: list.implicitHeight
            clip: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: list
                width: parent.width
                spacing: 8

                Repeater {
                    objectName: "apps"
                    model: page.shutdown.apps
                    BlockerRow {
                        width: list.width
                        shutdown: page.shutdown
                        // Whoever goes with the keyboard has to see where they are.
                        onActiveFocusChanged: {
                            if (activeFocus) {
                                scroller.contentY = Math.max(Math.min(scroller.contentY, y), y + height - scroller.height);
                            }
                        }
                    }
                }
                Repeater {
                    objectName: "inhibitors"
                    model: page.shutdown.inhibitors
                    Rectangle {
                        required property string who
                        required property string why
                        width: list.width
                        height: 76
                        radius: 8
                        color: Qt.rgba(1, 1, 1, 0.05)
                        border.width: 1
                        border.color: Qt.rgba(1, 1, 1, 0.08)

                        RowLayout {
                            anchors { fill: parent; leftMargin: 18; rightMargin: 16 }
                            spacing: 16
                            Kirigami.Icon {
                                Layout.preferredWidth: 40
                                Layout.preferredHeight: 40
                                source: "system-run"
                                isMask: true
                                color: "white"
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                Text {
                                    Layout.fillWidth: true
                                    text: who
                                    color: "white"
                                    elide: Text.ElideRight
                                    textFormat: Text.PlainText
                                    font.family: Kirigami.Theme.defaultFont.family
                                    font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
                                    font.weight: Font.DemiBold
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: why.length > 0 ? i18nc("@info %1 is why the system cannot be shut down yet", "The system has to finish this first: %1", why)
                                                         : i18nc("@info", "The system has to finish this first")
                                    color: Qt.rgba(1, 1, 1, 0.78)
                                    elide: Text.ElideRight
                                    textFormat: Text.PlainText
                                    font.family: Kirigami.Theme.defaultFont.family
                                    font.pointSize: Kirigami.Theme.defaultFont.pointSize
                                }
                            }
                        }
                    }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 28
            visible: !page.shutdown.leaving
            spacing: 10

            PlainButton {
                objectName: "saveAll"
                visible: page.shutdown.apps.savable > 1
                main: true
                text: i18nc("@action:button", "Save and close all")
                onClicked: page.shutdown.apps.saveAll()
            }
            Item {
                Layout.fillWidth: true
            }
            ForceButton {
                objectName: "force"
                visible: page.pending > 0
                offer: {
                    switch (page.shutdown.action) {
                    case Shutdown.Restart: return i18nc("@action:button", "Restart anyway");
                    case Shutdown.ShutDown: return i18nc("@action:button", "Shut down anyway");
                    default: return i18nc("@action:button", "Sign out anyway");
                    }
                }
                question: page.shutdown.apps.count > 0 ? i18nc("@action:button second press, to confirm", "Lose what is not saved")
                                                       : i18nc("@action:button second press, to confirm", "Do not wait for it")
                onConfirmed: page.shutdown.force()
            }
            PlainButton {
                id: cancel
                objectName: "cancel"
                focus: true
                text: i18nc("@action:button", "Cancel")
                onClicked: page.shutdown.cancel()
            }
        }
    }
}
