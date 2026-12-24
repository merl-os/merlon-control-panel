/*
 * From AbstractItem.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2016 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2020 Konrad Materka <materka@gmail.com>
 * SPDX-FileCopyrightText: 2020 Nate Graham <nate@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

/** An icon: alone on the taskbar, and over its name in the popup. */
PlasmaCore.ToolTipArea {
    id: root

    required property int index
    required property var model
    required property int status
    required property bool onTaskbar
    required property string itemId
    property alias text: label.text

    /** Where its drawing goes, and how big: see TrayIcons.weight(). */
    readonly property alias iconContainer: iconContainer
    property real iconWeight: 1
    readonly property int iconBox: onTaskbar ? trayBox : 28
    readonly property int trayBox: Plasmoid.configuration.iconSize
    /** In whole pixels of the screen, and even, so that it is sharp and in the middle. */
    readonly property real iconSize: 2 * Math.round(iconBox * iconWeight * Screen.devicePixelRatio / 2) / Screen.devicePixelRatio

    readonly property bool inHiddenLayout: !onTaskbar
    readonly property bool inVisibleLayout: onTaskbar
    readonly property bool urgent: status === PlasmaCore.Types.NeedsAttentionStatus || status === PlasmaCore.Types.RequiresAttentionStatus
    /** What it opens is on the screen. */
    property bool opened: false
    property bool effectivePressed: false

    signal activated(var pos)
    signal clicked(var mouse)
    signal pressed(var mouse)
    signal wheel(var wheel)
    signal contextMenu(var mouse)

    location: inHiddenLayout ? PlasmaCore.Types.Floating : Plasmoid.location

    // The same highlight as the rest of the taskbar.
    KSvg.FrameSvgItem {
        anchors.fill: parent
        visible: mouseArea.containsMouse || iconContainer.activeFocus || root.opened
        imagePath: root.onTaskbar ? "widgets/tasks" : "widgets/viewitem"
        prefix: "hover"
    }
    MouseArea {
        id: mouseArea
        // In the popup, over the widgets, so that they do not take the pointer. On the taskbar,
        // under them.
        z: root.inHiddenLayout ? 1 : 0
        anchors.fill: parent
        hoverEnabled: true
        propagateComposedEvents: true
        drag.filterChildren: true
        acceptedButtons: Qt.AllButtons
        onClicked: mouse => root.clicked(mouse)
        onPressed: mouse => {
            root.hideImmediately();
            root.pressed(mouse);
        }
        onPressAndHold: mouse => {
            if (mouse.button === Qt.LeftButton) {
                root.contextMenu(mouse);
            }
        }
        onWheel: wheel => {
            root.wheel(wheel);
            wheel.accepted = false; // the popup may have to scroll
        }
    }

    FocusScope {
        id: iconContainer

        readonly property bool pressed: root.effectivePressed || mouseArea.containsPress
        // Names that the pieces of Plasma look for.
        property alias container: root
        property alias inVisibleLayout: root.inVisibleLayout

        x: (parent.width - width) / 2
        y: root.onTaskbar ? (parent.height - height) / 2 : 10 + (root.iconBox - height) / 2
        width: root.iconSize
        height: root.iconSize
        focus: true
        activeFocusOnTab: true
        scale: pressed ? 0.88 : 1
        Accessible.name: root.text
        Accessible.description: root.subText
        Accessible.role: Accessible.Button
        Accessible.onPressAction: root.activated(Plasmoid.popupPosition(iconContainer, width / 2, height / 2))
        Keys.onPressed: event => {
            switch (event.key) {
            case Qt.Key_Space:
            case Qt.Key_Enter:
            case Qt.Key_Return:
            case Qt.Key_Select:
                root.activated(Qt.point(width / 2, height / 2));
                event.accepted = true;
                break;
            case Qt.Key_Menu:
                root.contextMenu(null);
                event.accepted = true;
                break;
            }
        }

        Behavior on scale {
            NumberAnimation {
                duration: Kirigami.Units.shortDuration
                easing.type: Easing.OutCubic
            }
        }
    }
    // It asks for attention without moving: an application may be like this for days.
    Rectangle {
        visible: root.urgent
        anchors.horizontalCenter: iconContainer.right
        anchors.verticalCenter: iconContainer.top
        anchors.horizontalCenterOffset: -1
        anchors.verticalCenterOffset: 2
        width: 7
        height: 7
        radius: 3.5
        color: Kirigami.Theme.neutralTextColor
        border.width: 1
        border.color: Kirigami.Theme.backgroundColor
    }
    PlasmaComponents.Label {
        id: label
        visible: root.inHiddenLayout
        anchors {
            top: parent.top
            topMargin: 10 + root.iconBox + 6
            left: parent.left
            right: parent.right
            leftMargin: 4
            rightMargin: 4
        }
        horizontalAlignment: Text.AlignHCenter
        maximumLineCount: 2
        wrapMode: Text.Wrap
        elide: Text.ElideRight
        textFormat: Text.PlainText
        font: Kirigami.Theme.smallFont
        lineHeight: 0.95
    }
}
