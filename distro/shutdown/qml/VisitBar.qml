import QtQuick
import org.kde.kirigami as Kirigami
import org.merlos.shutdown.types

/** At the top of the screen while the user is in an application that did not let the session end. */
Rectangle {
    id: bar

    required property Shutdown shutdown
    readonly property color accent: Kirigami.Theme.highlightColor

    width: row.implicitWidth + 32
    height: 56
    radius: 8
    color: Qt.hsla(Math.max(0, accent.hslHue), Math.min(0.7, accent.hslSaturation), 0.2, 1)
    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.2)

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 10

        Text {
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, 520)
            rightPadding: 14
            text: {
                switch (bar.shutdown.action) {
                case Shutdown.Restart: return i18nc("@info", "The restart is waiting for %1", bar.shutdown.visited);
                case Shutdown.ShutDown: return i18nc("@info", "The shutdown is waiting for %1", bar.shutdown.visited);
                default: return i18nc("@info", "Signing out is waiting for %1", bar.shutdown.visited);
                }
            }
            color: "white"
            elide: Text.ElideRight
            textFormat: Text.PlainText
            font.family: Kirigami.Theme.defaultFont.family
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.05
        }
        PlainButton {
            objectName: "resume"
            main: true
            text: i18nc("@action:button go back to shutting down", "Go on")
            onClicked: bar.shutdown.resume()
        }
        PlainButton {
            objectName: "cancel"
            text: i18nc("@action:button", "Cancel")
            onClicked: bar.shutdown.cancel()
        }
    }
}
