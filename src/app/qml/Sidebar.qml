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
        anchors.topMargin: 4
        spacing: 8

        // Under the title bar, where Windows 11 has it, rather than next to the title.
        T.AbstractButton {
            id: back
            objectName: "back"

            implicitWidth: 40
            implicitHeight: 36
            hoverEnabled: true
            focusPolicy: Qt.StrongFocus
            enabled: Navigator.canGoBack || root.searching
            text: i18nc("@action:button", "Back")
            onClicked: Navigator.back()
            Keys.onReturnPressed: click()
            Keys.onEnterPressed: click()

            background: Rectangle {
                radius: 4
                color: Qt.alpha(Kirigami.Theme.textColor, back.down ? 0.04 : back.hovered && back.enabled ? 0.06 : 0)
                border.width: back.visualFocus ? 1 : 0
                border.color: Kirigami.Theme.focusColor
            }
            contentItem: Item {
                Glyph {
                    anchors.centerIn: parent
                    implicitWidth: 20
                    implicitHeight: 20
                    name: "arrow_left"
                    color: root.Kirigami.Theme.textColor // disabled, it would fade twice
                    opacity: back.enabled ? 1 : 0.35
                }
            }

            QQC2.ToolTip.text: text
            QQC2.ToolTip.visible: hovered
            QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
        }

        T.AbstractButton {
            id: account
            Layout.fillWidth: true
            implicitHeight: 72
            hoverEnabled: true
            text: SystemInfo.userName
            onClicked: Navigator.openModule("kcm_users")

            background: Rectangle {
                radius: 4
                color: Qt.alpha(Kirigami.Theme.textColor, account.hovered ? 0.05 : 0)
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
                Rectangle {
                    Layout.leftMargin: 8
                    implicitWidth: 52
                    implicitHeight: 52
                    radius: 26
                    visible: SystemInfo.avatar.toString().length === 0
                    color: Qt.alpha(Kirigami.Theme.textColor, 0.09)

                    Glyph {
                        anchors.centerIn: parent
                        implicitWidth: 28
                        implicitHeight: 28
                        name: "person"
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        Layout.fillWidth: true
                        text: SystemInfo.userName
                        font.family: Kirigami.Theme.defaultFont.family
                        font.pointSize: Kirigami.Theme.defaultFont.pointSize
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

        QQC2.TextField {
            id: search
            Layout.fillWidth: true
            Layout.bottomMargin: 6
            rightPadding: 36
            placeholderText: i18nc("@info:placeholder", "Find a setting")
            inputMethodHints: Qt.ImhNoPredictiveText
            onTextChanged: Navigator.query = text
            Component.onCompleted: forceActiveFocus()
            Keys.onEscapePressed: event => {
                event.accepted = text.length > 0;
                clear();
            }
            Accessible.searchEdit: true

            // Windows 11 has the magnifying glass at the end, where it turns into a cross.
            T.AbstractButton {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 34
                enabled: search.text.length > 0
                text: i18nc("@action:button", "Clear search")
                onClicked: search.clear()

                Glyph {
                    anchors.centerIn: parent
                    implicitWidth: 20
                    implicitHeight: 20
                    opacity: 0.8
                    color: root.Kirigami.Theme.textColor // also with nothing to clear
                    name: parent.enabled ? "dismiss" : "search"
                }
                HoverHandler {
                    cursorShape: parent.enabled ? Qt.ArrowCursor : Qt.IBeamCursor
                }
            }
            Shortcut {
                sequences: [StandardKey.Find]
                onActivated: {
                    search.forceActiveFocus(Qt.ShortcutFocusReason);
                    search.selectAll();
                }
            }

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
                spacing: 4

                SidebarItem {
                    Layout.fillWidth: true
                    text: i18nc("@title home page", "Home")
                    glyph: "merlon-home"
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
                        glyph: modelData.glyph
                        current: !root.searching && root.currentSection === modelData.id
                        onClicked: Navigator.openSection(modelData.id)
                    }
                }
            }
        }
    }
}
