/*
 * From ExpanderArrow.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2013 Sebastian Kügler <sebas@kde.org>
 * SPDX-FileCopyrightText: 2015 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

/** Opens the icons that are out of sight. */
PlasmaCore.ToolTipArea {
    id: root

    readonly property bool opened: systemTrayState.expanded && !systemTrayState.activeApplet
    property bool wasOpen: false

    implicitWidth: 28
    implicitHeight: 28
    activeFocusOnTab: true
    location: Plasmoid.location
    mainText: opened ? "" : i18nc("@info:tooltip", "Show hidden icons")
    active: !opened
    Accessible.name: i18nc("@action:button", "Show hidden icons")
    Accessible.role: Accessible.Button
    Accessible.onPressAction: toggle(opened)
    Keys.onSpacePressed: toggle(opened)
    Keys.onReturnPressed: toggle(opened)
    Keys.onEnterPressed: toggle(opened)

    function toggle(open: bool): void {
        systemTrayState.setActiveApplet(null);
        systemTrayState.expanded = !open;
    }

    KSvg.FrameSvgItem {
        anchors.fill: parent
        visible: pointer.containsMouse || root.activeFocus || root.opened
        imagePath: "widgets/tasks"
        prefix: "hover"
    }
    MouseArea {
        id: pointer
        anchors.fill: parent
        hoverEnabled: true
        // A press outside of the popup closes it, so by the click it is always closed.
        onPressed: root.wasOpen = root.opened
        onClicked: root.toggle(root.wasOpen)
    }
    Kirigami.Icon {
        anchors.centerIn: parent
        width: 16
        height: 16
        source: "arrow-up-symbolic"
        isMask: true
        color: Kirigami.Theme.textColor
        rotation: {
            const closed = {
                [PlasmaCore.Types.TopEdge]: 180,
                [PlasmaCore.Types.LeftEdge]: 90,
                [PlasmaCore.Types.RightEdge]: -90
            }[Plasmoid.location] ?? 0;
            return root.opened ? closed + 180 : closed;
        }
        Behavior on rotation {
            NumberAnimation {
                duration: Kirigami.Units.longDuration
                easing.type: Easing.OutCubic
            }
        }
    }
}
