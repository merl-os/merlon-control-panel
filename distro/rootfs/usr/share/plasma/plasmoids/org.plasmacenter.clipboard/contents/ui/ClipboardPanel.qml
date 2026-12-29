pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kitemmodels as KItemModels
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.workspace.dbus as DBus
import org.plasmacenter.clipboard

/** What opens from the button: what is copied, what clears it, and when it is cleared on its own. */
Item {
    id: root

    required property var widget
    required property SystemClipboard clipboard
    required property var history

    Layout.minimumWidth: 360
    Layout.preferredWidth: 360
    Layout.maximumWidth: 360
    Layout.minimumHeight: column.implicitHeight + 32
    Layout.preferredHeight: Layout.minimumHeight
    Layout.maximumHeight: Layout.minimumHeight
    focus: true
    Keys.onEscapePressed: widget.expanded = false

    /** Also the history, or a password would still be there. Only the starred ones stay, as they are to be kept. */
    function clear(): void {
        const uuid = history.KItemModels.KRoleNames.role("uuid");
        const starred = history.KItemModels.KRoleNames.role("starred");
        // From the oldest one: whatever is left first goes to the clipboard.
        for (let row = history.count - 1; row >= 0; --row) {
            const index = history.index(row, 0);
            if (!history.data(index, starred)) {
                history.remove(history.data(index, uuid));
            }
        }
        // What is not in the history: images and passwords.
        clipboard.clear();
        if (history.count > 0) {
            restored.start();
        }
        widget.expanded = false;
    }

    function openHistory(): void {
        DBus.SessionBus.asyncCall({
            service: "org.kde.klipper",
            path: "/klipper",
            iface: "org.kde.klipper.klipper",
            member: "showKlipperPopupMenu",
            arguments: []
        } as DBus.dbusMessage);
        widget.expanded = false;
    }

    // Plasma puts in the clipboard the first one that stays, a moment later.
    Timer {
        id: restored
        interval: 1000
    }
    Connections {
        target: root.clipboard
        enabled: restored.running
        function onChanged(): void {
            if (root.widget.full) {
                restored.stop();
                root.clipboard.clear();
            }
        }
    }

    AutoClear {
        id: timer
        active: root.widget.expanded
    }

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 4

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    text: i18nc("@title", "Clipboard")
                    textFormat: Text.PlainText
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                    Accessible.role: Accessible.Heading
                }
                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    visible: root.widget.full
                    text: preview.item?.summary ?? root.widget.kindText
                    textFormat: Text.PlainText
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                    elide: Text.ElideRight
                }
            }
            FlatButton {
                icon.name: "view-history-symbolic"
                text: i18nc("@action:button", "See the history")
                onClicked: root.openHistory()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: Math.max(64, preview.implicitHeight + 24)
            radius: 6
            color: Qt.alpha(Kirigami.Theme.textColor, 0.055)
            border.width: 1
            border.color: Qt.alpha(Kirigami.Theme.textColor, 0.07)

            Loader {
                id: preview
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 12
                // What is copied is not asked for until it is going to be seen.
                active: root.widget.expanded
                sourceComponent: {
                    switch (root.clipboard.kind) {
                    case SystemClipboard.Text:
                        return text;
                    case SystemClipboard.Image:
                        return image;
                    case SystemClipboard.Files:
                        return files;
                    }
                    return note;
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: timer.known
            spacing: 12

            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: i18nc("@label:listbox", "Clear on its own")
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }
            PlasmaComponents.ComboBox {
                id: times
                Layout.preferredWidth: 132
                Accessible.name: i18nc("@label:listbox", "Clear on its own")
                model: timer.times.map(time => timer.textOf(time))
                currentIndex: timer.times.indexOf(timer.seconds)
                onActivated: index => timer.choose(timer.times[index])
            }
        }
        PlasmaComponents.Label {
            Layout.fillWidth: true
            visible: timer.known && timer.seconds > 0 && !timer.watched
            text: i18nc("@info", "It is not cleared now: the monitor of Security is stopped.")
            textFormat: Text.PlainText
            font: Kirigami.Theme.smallFont
            wrapMode: Text.Wrap
            color: Kirigami.Theme.neutralTextColor
        }
        TextButton {
            Layout.fillWidth: true
            enabled: root.widget.full || root.history.count > root.history.starredCount
            opacity: enabled ? 1 : 0.5
            text: i18nc("@action:button", "Clear now")
            onClicked: root.clear()
        }
    }

    Component {
        id: text

        PlasmaComponents.Label {
            readonly property string whole: root.clipboard.text
            readonly property string summary: i18ncp("@info", "Text of %1 character", "Text of %1 characters", whole.length)

            // The rest would not be seen, and measuring it takes time.
            text: whole.slice(0, 1000).trim()
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 8
            elide: Text.ElideRight
        }
    }
    Component {
        id: image

        ImagePreview {
            source: root.clipboard.image
        }
    }
    Component {
        id: files

        FilesPreview {
            urls: root.clipboard.urls
        }
    }
    Component {
        id: note

        PlasmaComponents.Label {
            text: root.clipboard.kind === SystemClipboard.Empty ? i18nc("@info", "What you copy will be seen here")
                : root.clipboard.kind === SystemClipboard.Password ? i18nc("@info", "A password is copied, and it is not shown")
                : i18nc("@info", "It can only be seen in the application where it was copied")
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            opacity: 0.7
        }
    }
}
