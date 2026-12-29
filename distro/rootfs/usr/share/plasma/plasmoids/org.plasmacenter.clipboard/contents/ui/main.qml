import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.private.clipboard as Klipper
import org.plasmacenter.clipboard

/** Whether there is something in the clipboard. A click shows what, and clears it. */
PlasmoidItem {
    id: root

    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical

    readonly property bool full: board.kind !== SystemClipboard.Empty
    readonly property string kindText: {
        switch (board.kind) {
        case SystemClipboard.Password:
            return i18nc("@info what is in the clipboard", "A password");
        case SystemClipboard.Files:
            return i18nc("@info what is in the clipboard", "Files or links");
        case SystemClipboard.Image:
            return i18nc("@info what is in the clipboard", "An image");
        case SystemClipboard.Text:
            return i18nc("@info what is in the clipboard", "Text");
        case SystemClipboard.Other:
            return i18nc("@info what is in the clipboard", "Something of an application");
        }
        return i18nc("@info what is in the clipboard", "It is empty");
    }

    SystemClipboard {
        id: board
    }
    Klipper.HistoryModel {
        id: past
    }
    // The history of Plasma, and its shortcut, only work while a widget has it.
    Klipper.KlipperInterface {
        id: klipper
    }

    toolTipMainText: Plasmoid.title
    toolTipSubText: kindText
    switchWidth: Kirigami.Units.gridUnit * 12
    switchHeight: Kirigami.Units.gridUnit * 8

    PlasmaCore.Action {
        id: configureAction
        text: i18nc("@action:inmenu", "Clipboard Settings…")
        icon.name: "configure"
        onTriggered: klipper.configure()
    }
    Component.onCompleted: Plasmoid.setInternalAction("configure", configureAction)

    compactRepresentation: MouseArea {
        id: button

        Layout.minimumWidth: root.vertical ? 0 : icon.implicitWidth + 16
        Layout.maximumWidth: root.vertical ? Infinity : Layout.minimumWidth
        Layout.minimumHeight: root.vertical ? icon.implicitHeight + 16 : 0
        hoverEnabled: true
        activeFocusOnTab: true
        onClicked: root.expanded = !root.expanded
        Accessible.name: Plasmoid.title
        Accessible.description: root.kindText
        Accessible.role: Accessible.Button
        Keys.onSpacePressed: root.expanded = !root.expanded
        Keys.onReturnPressed: root.expanded = !root.expanded

        // The same highlight as the buttons of the task manager.
        KSvg.FrameSvgItem {
            anchors.fill: parent
            visible: button.containsMouse || root.expanded
            imagePath: "widgets/tasks"
            prefix: "hover"
        }
        Kirigami.Icon {
            id: icon
            anchors.centerIn: parent
            // As the icons of the tray. The drawing fills four fifths.
            implicitWidth: Plasmoid.configuration.iconSize
            implicitHeight: Plasmoid.configuration.iconSize
            roundToIconSize: false
            source: "klipper-symbolic"
            isMask: true
            color: Kirigami.Theme.textColor
            opacity: root.full ? 1 : 0.5
        }
        Rectangle {
            readonly property int size: Math.round(icon.width * 0.4)

            anchors.right: icon.right
            anchors.bottom: icon.bottom
            width: size
            height: size
            radius: size / 2
            visible: root.full
            color: Kirigami.Theme.highlightColor
            // Apart from the drawing under it.
            border.width: 1
            border.color: Kirigami.Theme.backgroundColor
        }
    }

    fullRepresentation: ClipboardPanel {
        widget: root
        clipboard: board
        history: past
    }
}
