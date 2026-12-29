pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.coreaddons as KCoreAddons
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.plasmacenter.clipboard

/** The files that are copied. If they are many, those of each kind together. */
ColumnLayout {
    id: root

    property alias urls: files.urls
    readonly property string summary: {
        const parts = [
            files.folders > 0 ? i18ncp("@info", "%1 folder", "%1 folders", files.folders) : "",
            files.files > 0 ? i18ncp("@info", "%1 file", "%1 files", files.files) : "",
            files.links > 0 ? i18ncp("@info", "%1 link", "%1 links", files.links) : ""
        ].filter(part => part.length > 0);
        return parts.length < 2 ? parts.join("") : i18nc("@info two amounts, as in 2 folders and 5 files", "%1 and %2", parts.slice(0, -1).join(", "), parts[parts.length - 1]);
    }

    function titleOf(group: copiedGroup): string {
        if (group.count === 1) {
            return group.names[0];
        }
        switch (group.kind) {
        case CopiedGroup.Folder:
            return i18ncp("@info", "%1 folder", "%1 folders", group.count);
        case CopiedGroup.Image:
            return i18ncp("@info", "%1 image", "%1 images", group.count);
        case CopiedGroup.Video:
            return i18ncp("@info", "%1 video", "%1 videos", group.count);
        case CopiedGroup.Audio:
            return i18ncp("@info", "%1 audio file", "%1 audio files", group.count);
        case CopiedGroup.Document:
            return i18ncp("@info", "%1 document", "%1 documents", group.count);
        case CopiedGroup.Archive:
            return i18ncp("@info", "%1 compressed file", "%1 compressed files", group.count);
        case CopiedGroup.Link:
            return i18ncp("@info", "%1 link", "%1 links", group.count);
        }
        return i18ncp("@info files that are not images, documents nor any other known kind", "%1 other file", "%1 other files", group.count);
    }
    function detailOf(group: copiedGroup): string {
        if (group.count > 1) {
            return group.names.join(", ");
        }
        return group.inside === 0 ? i18nc("@info", "Empty folder")
            : group.inside > 0 ? i18ncp("@info what a folder has in it", "Folder with %1 item", "Folder with %1 items", group.inside)
            : group.size >= 0 ? KCoreAddons.Format.formatByteSize(group.size) : "";
    }
    function iconOf(kind: int): string {
        return ({
            [CopiedGroup.Folder]: "folder",
            [CopiedGroup.Image]: "image-x-generic",
            [CopiedGroup.Video]: "video-x-generic",
            [CopiedGroup.Audio]: "audio-x-generic",
            [CopiedGroup.Document]: "x-office-document",
            [CopiedGroup.Archive]: "package-x-generic",
            [CopiedGroup.Link]: "text-html"
        })[kind] ?? "unknown";
    }

    spacing: 8

    CopiedFiles {
        id: files
    }
    Repeater {
        model: files.groups

        RowLayout {
            id: row
            required property copiedGroup modelData
            readonly property string detail: root.detailOf(modelData)

            Layout.fillWidth: true
            spacing: 10

            // That of the clipboard of Plasma: a small picture of the file or, without it, its icon.
            Image {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: row.modelData.count === 1
                asynchronous: true
                fillMode: Image.PreserveAspectFit
                sourceSize: Qt.size(64, 64)
                source: visible ? `image://klipperpreview/${row.modelData.url}` : ""
            }
            Kirigami.Icon {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                visible: row.modelData.count > 1
                source: root.iconOf(row.modelData.kind)
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    text: root.titleOf(row.modelData)
                    textFormat: Text.PlainText
                    elide: Text.ElideMiddle
                }
                PlasmaComponents.Label {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: row.detail
                    textFormat: Text.PlainText
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                    elide: Text.ElideRight
                }
            }
        }
    }
}
