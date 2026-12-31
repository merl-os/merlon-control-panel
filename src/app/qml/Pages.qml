import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** Everything that is not a module: home, sections and search results. */
Rectangle {
    id: root

    readonly property bool searching: Navigator.query.length > 0
    readonly property bool home: !searching && Navigator.section.length === 0
    readonly property bool about: !searching && Navigator.section === "about" && Navigator.module.length === 0
    readonly property bool updates: !searching && Navigator.section === "update" && Navigator.module.length === 0
    readonly property bool taskbar: !searching && Navigator.section === "taskbar"
    readonly property var entries: {
        Catalog.revision; // ask again when it changes
        return searching ? Catalog.search(Navigator.query) : home ? Catalog.recommended() : Catalog.entriesIn(Navigator.section);
    }

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window
    color: Kirigami.Theme.backgroundColor

    Connections {
        target: Navigator
        function onLocationChanged() {
            scroll.contentItem.contentY = 0;
            entrance.restart();
        }
    }

    // Pages slide up a little when they appear.
    ParallelAnimation {
        id: entrance
        NumberAnimation { target: slide; property: "y"; from: 24; to: 0; duration: Kirigami.Units.longDuration; easing.type: Easing.OutCubic }
        NumberAnimation { target: cards; property: "opacity"; from: 0; to: 1; duration: Kirigami.Units.longDuration }
    }

    PageTitle {
        id: title
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 20
        anchors.leftMargin: 24
        anchors.rightMargin: 24
    }

    QQC2.ScrollView {
        id: scroll
        anchors.top: title.bottom
        anchors.topMargin: 20
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        contentWidth: availableWidth

        ColumnLayout {
            id: cards
            x: 24
            width: Math.min(scroll.availableWidth - 48, 1000)
            spacing: 4
            transform: Translate { id: slide }

            DeviceCard {
                Layout.fillWidth: true
                Layout.bottomMargin: 16
                visible: root.home || root.about || (!root.searching && Navigator.section === "system")
                shortcuts: !root.about
            }
            Loader {
                Layout.fillWidth: true
                active: root.about
                visible: active
                sourceComponent: ColumnLayout {
                    spacing: 4

                    SpecsCard {
                        Layout.fillWidth: true
                        title: i18nc("@title:group", "Device specifications")
                        glyph: "laptop"
                        specs: [{ label: i18nc("@label", "Device name"), value: HostName.name }, ...SystemInfo.deviceSpecs]
                    }
                    SpecsCard {
                        Layout.fillWidth: true
                        title: i18nc("@title:group", "Software specifications")
                        glyph: "window"
                        specs: SystemInfo.softwareSpecs
                    }
                }
            }
            Loader {
                Layout.fillWidth: true
                active: root.updates
                visible: active
                sourceComponent: UpdatePanel {}
            }
            Loader {
                Layout.fillWidth: true
                active: root.taskbar
                visible: active
                sourceComponent: TaskbarPanel {}
            }
            Text {
                Layout.topMargin: root.home ? 0 : 20
                Layout.bottomMargin: 6
                visible: root.home || root.about || root.updates
                text: {
                    if (root.updates) {
                        return i18nc("@title:group", "More options");
                    }
                    return root.about ? i18nc("@title:group", "Detailed information") : i18nc("@title:group", "Recommended settings");
                }
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
            }
            SettingsCard {
                Layout.fillWidth: true
                visible: root.about && TaskManager.home.toString().length > 0
                text: i18nc("@title another application", "Task Manager")
                description: i18nc("@info", "What is running, and how much of the processor, the memory, the disks and the graphics it is using")
                glyph: "pulse"
                actionGlyph: "window_multiple"
                onClicked: Qt.openUrlExternally(TaskManager.home)
            }
            Repeater {
                model: root.entries

                SettingsCard {
                    required property var modelData

                    Layout.fillWidth: true
                    text: modelData.name
                    // In search results, where it is says more than what it does.
                    description: root.searching ? Catalog.path(modelData.section).map(step => step.name).join(" › ") : modelData.description
                    glyph: modelData.glyph
                    icon.name: modelData.icon ?? ""
                    onClicked: modelData.isSection ? Navigator.openSection(modelData.id) : Navigator.openModule(modelData.id)
                }
            }
            SettingsCard {
                Layout.fillWidth: true
                visible: root.updates && !Updates.includesApps && Store.library.toString().length > 0
                text: i18nc("@title", "App updates")
                description: i18nc("@info", "Apps are updated from the Store")
                icon.name: "appstore"
                actionGlyph: "window_multiple"
                onClicked: Qt.openUrlExternally(Store.library)
            }
            VersionsCard {
                Layout.fillWidth: true
                visible: root.updates && Updates.versions.length > 0
            }
            SettingsCard {
                Layout.fillWidth: true
                visible: root.updates && !Updates.includesSystem
                text: i18nc("@title", "System packages")
                description: i18nc("@info", "On this system they are updated from Discover")
                glyph: "laptop"
                actionGlyph: "window_multiple"
                onClicked: Updates.openDiscover()
            }
            Text {
                Layout.topMargin: 40
                Layout.alignment: Qt.AlignHCenter
                visible: root.searching && root.entries.length === 0
                text: i18nc("@info", "No settings found")
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
            }
            Item { implicitHeight: 24 }
        }
    }
}
