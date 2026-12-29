pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PlasmaComponents

/** The files that are copied, by their name; or the addresses, if they are not files. */
ColumnLayout {
    id: root

    property list<string> urls
    readonly property int most: 5
    readonly property bool local: urls.every(url => url.startsWith("file:"))
    readonly property string summary: local ? i18ncp("@info", "%1 file or folder", "%1 files or folders", urls.length)
                                            : i18ncp("@info", "%1 link", "%1 links", urls.length)

    function nameOf(url: string): string {
        if (!url.startsWith("file:")) {
            return url;
        }
        const name = url.replace(/\/+$/, "").split("/").pop();
        try {
            return decodeURIComponent(name);
        } catch (error) {
            return name; // it is not in UTF-8
        }
    }

    spacing: 8

    Repeater {
        model: root.urls.slice(0, root.most)

        RowLayout {
            id: row
            required property string modelData

            Layout.fillWidth: true
            spacing: 10

            // That of the clipboard of Plasma: a small picture of the file or, without it, its icon.
            Image {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                asynchronous: true
                fillMode: Image.PreserveAspectFit
                sourceSize: Qt.size(64, 64)
                source: `image://klipperpreview/${row.modelData}`
            }
            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: root.nameOf(row.modelData)
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
            }
        }
    }
    PlasmaComponents.Label {
        Layout.fillWidth: true
        visible: root.urls.length > root.most
        text: i18ncp("@info files that are not shown", "And %1 more", "And %1 more", root.urls.length - root.most)
        textFormat: Text.PlainText
        opacity: 0.7
    }
}
