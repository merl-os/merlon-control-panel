import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.core

/** Back button and "Section › Module" breadcrumbs, as in Windows 11. */
RowLayout {
    id: root

    readonly property bool searching: Navigator.query.length > 0
    readonly property bool inModule: !searching && Navigator.module.length > 0
    readonly property var path: Catalog.path(Navigator.section)
    readonly property real titleSize: Kirigami.Theme.defaultFont.pointSize * 1.9

    spacing: 10

    QQC2.ToolButton {
        icon.name: "go-previous-symbolic"
        display: QQC2.AbstractButton.IconOnly
        text: i18nc("@action:button", "Back")
        enabled: Navigator.canGoBack || root.searching
        onClicked: Navigator.back()

        QQC2.ToolTip.text: text
        QQC2.ToolTip.visible: hovered
        QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
    }

    Repeater {
        // Everything on the way to this page, but not the page itself.
        model: root.searching ? [] : root.inModule && Catalog.onlyModuleIn(Navigator.section) !== Navigator.module ? root.path : root.path.slice(0, -1)

        RowLayout {
            id: step

            required property var modelData

            spacing: root.spacing

            Text {
                text: step.modelData.name
                font.family: Kirigami.Theme.defaultFont.family
                font.pointSize: root.titleSize
                font.weight: Font.DemiBold
                color: Kirigami.Theme.textColor
                opacity: hover.hovered ? 1 : 0.65

                HoverHandler {
                    id: hover
                    cursorShape: Qt.PointingHandCursor
                }
                TapHandler {
                    onTapped: Navigator.openSection(step.modelData.id)
                }
            }
            Kirigami.Icon {
                implicitWidth: 16
                implicitHeight: 16
                opacity: 0.65
                source: "go-next-symbolic"
            }
        }
    }
    Text {
        Layout.fillWidth: true
        text: {
            if (root.searching) {
                return i18nc("@title", "Results for “%1”", Navigator.query);
            }
            if (root.inModule) {
                return Catalog.module(Navigator.module).name ?? "";
            }
            return Catalog.section(Navigator.section).name ?? i18nc("@title home page", "Home");
        }
        font.family: Kirigami.Theme.defaultFont.family
        font.pointSize: root.titleSize
        font.weight: Font.DemiBold
        color: Kirigami.Theme.textColor
        elide: Text.ElideRight
        Accessible.role: Accessible.Heading
    }
}
