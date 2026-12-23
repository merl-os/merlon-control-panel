import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

Rectangle {
    id: root

    readonly property bool searching: Navigator.query.length > 0
    readonly property string currentSection: Catalog.path(Navigator.section)[0]?.id ?? ""

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window
    color: Kirigami.Theme.backgroundColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        T.AbstractButton {
            id: account
            Layout.fillWidth: true
            Layout.topMargin: 8
            implicitHeight: 72
            hoverEnabled: true
            text: SystemInfo.userName
            onClicked: Navigator.openModule("kcm_users")

            background: Rectangle {
                radius: 6
                color: Qt.alpha(Kirigami.Theme.textColor, account.hovered ? 0.06 : 0)
            }
            contentItem: RowLayout {
                spacing: 12

                Kirigami.ShadowedImage {
                    Layout.leftMargin: 8
                    implicitWidth: 52
                    implicitHeight: 52
                    radius: 26
                    visible: SystemInfo.avatar.toString().length > 0
                    source: SystemInfo.avatar
                    fillMode: Image.PreserveAspectCrop
                }
                Kirigami.Icon {
                    Layout.leftMargin: 8
                    implicitWidth: 52
                    implicitHeight: 52
                    visible: SystemInfo.avatar.toString().length === 0
                    source: "user-identity"
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        Layout.fillWidth: true
                        text: SystemInfo.userName
                        font.family: Kirigami.Theme.defaultFont.family
                        font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
                        font.weight: Font.DemiBold
                        color: Kirigami.Theme.textColor
                        elide: Text.ElideRight
                    }
                    Text {
                        Layout.fillWidth: true
                        text: i18nc("@label kind of user account", "Local account")
                        font: Kirigami.Theme.smallFont
                        color: Kirigami.Theme.textColor
                        opacity: 0.7
                        elide: Text.ElideRight
                    }
                }
            }
        }

        Kirigami.SearchField {
            id: search
            Layout.fillWidth: true
            placeholderText: i18nc("@info:placeholder", "Find a setting")
            onTextChanged: Navigator.query = text
            Component.onCompleted: forceActiveFocus()

            Connections {
                target: Navigator
                function onQueryChanged() {
                    if (search.text !== Navigator.query) {
                        search.text = Navigator.query;
                    }
                }
            }
        }

        QQC2.ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth

            ColumnLayout {
                width: scroll.availableWidth
                spacing: 3

                SidebarItem {
                    Layout.fillWidth: true
                    text: i18nc("@title home page", "Home")
                    icon.name: "go-home"
                    current: !root.searching && Navigator.section.length === 0
                    onClicked: Navigator.openHome()
                }
                Repeater {
                    model: {
                        Catalog.revision; // ask again when it changes
                        return Catalog.sections();
                    }

                    SidebarItem {
                        required property var modelData

                        Layout.fillWidth: true
                        text: modelData.name
                        icon.name: modelData.icon
                        current: !root.searching && root.currentSection === modelData.id
                        onClicked: Navigator.openSection(modelData.id)
                    }
                }
            }
        }
    }
}
