import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.merlos.shutdown.types

/** An application that is still open, and what can be done with it. */
Rectangle {
    id: row

    required property string name
    required property string title
    required property string icon
    required property int status
    required property bool savable
    required property double pid
    required property Shutdown shutdown
    readonly property bool busy: status === Apps.Closing || status === Apps.Saving || status === Apps.Ending

    implicitHeight: 76
    radius: 8
    color: Qt.rgba(1, 1, 1, 0.09)
    border.width: 1
    border.color: Qt.rgba(1, 1, 1, 0.08)

    RowLayout {
        anchors { fill: parent; leftMargin: 18; rightMargin: 16 }
        spacing: 16

        Kirigami.Icon {
            Layout.preferredWidth: 40
            Layout.preferredHeight: 40
            source: row.icon
            fallback: "application-x-executable"
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: row.title.length > 0 && row.title !== row.name ? i18nc("name of an application, and title of its window", "%1 · %2", row.name, row.title) : row.name
                color: "white"
                elide: Text.ElideRight
                textFormat: Text.PlainText
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
                font.weight: Font.DemiBold
            }
            Text {
                Layout.fillWidth: true
                text: {
                    switch (row.status) {
                    case Apps.Unsaved: return i18nc("@info state of an application", "It has changes that are not saved");
                    case Apps.Asking: return i18nc("@info state of an application", "It is asking you something before it closes");
                    case Apps.Open: return i18nc("@info state of an application", "It is still open. It may be waiting for you");
                    case Apps.NotResponding: return i18nc("@info state of an application", "It is not responding");
                    case Apps.Saving: return i18nc("@info state of an application", "Saving…");
                    case Apps.Ending: return i18nc("@info state of an application", "Forcing it to close…");
                    default: return i18nc("@info state of an application", "Closing…");
                    }
                }
                color: Qt.rgba(1, 1, 1, 0.78)
                elide: Text.ElideRight
                textFormat: Text.PlainText
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize
            }
        }
        PlainButton {
            objectName: "save"
            visible: row.savable && !row.busy
            main: true
            text: i18nc("@action:button", "Save and close")
            onClicked: row.shutdown.apps.save(row.pid)
        }
        PlainButton {
            objectName: "visit"
            visible: !row.busy && row.status !== Apps.NotResponding
            main: row.status === Apps.Asking
            text: row.status === Apps.Asking ? i18nc("@action:button go to the application that is asking", "Answer") : i18nc("@action:button go to the application", "Show")
            onClicked: row.shutdown.visit(row.pid)
        }
        PlainButton {
            objectName: "close"
            visible: row.status === Apps.Unsaved || row.status === Apps.Open
            text: i18nc("@action:button", "Close")
            onClicked: row.shutdown.apps.close(row.pid)
        }
        ForceButton {
            objectName: "end"
            visible: row.status !== Apps.Ending
            offer: i18nc("@action:button", "Force to close")
            onConfirmed: row.shutdown.apps.end(row.pid)
        }
    }
}
