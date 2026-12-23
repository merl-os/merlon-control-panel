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
    readonly property var modules: searching ? Catalog.search(Navigator.query)
                                 : home ? Catalog.recommended()
                                 : Catalog.modulesIn(Navigator.section)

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
                visible: root.home
            }
            Text {
                Layout.topMargin: 20
                Layout.bottomMargin: 6
                visible: root.home
                text: i18nc("@title:group", "Recommended settings")
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
            }
            Repeater {
                model: root.modules

                SettingsCard {
                    required property var modelData

                    Layout.fillWidth: true
                    text: modelData.name
                    description: modelData.description
                    icon.name: modelData.icon
                    onClicked: Navigator.openModule(modelData.id)
                }
            }
            Text {
                Layout.topMargin: 40
                Layout.alignment: Qt.AlignHCenter
                visible: root.searching && root.modules.length === 0
                text: i18nc("@info", "No settings found")
                font: Kirigami.Theme.defaultFont
                color: Kirigami.Theme.textColor
                opacity: 0.7
            }
            Item { implicitHeight: 24 }
        }
    }
}
