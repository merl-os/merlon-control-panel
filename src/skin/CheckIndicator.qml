/*
 * Takes the place of CheckIndicator.qml of qqc2-desktop-style, and keeps parts of it (LGPL-3.0-only OR GPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2017 The Qt Company Ltd.
 * SPDX-FileCopyrightText: 2023 ivan tkachenko <me@ratijas.tk>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/**
 * Check boxes and radio buttons with the Windows 11 look. Stands in for the desktop
 * style's CheckIndicator, whose interface it keeps. Our FormLayout and FormEntry can
 * ask for a switch instead.
 */
Item {
    id: root

    property T.Control control
    property bool drawIcon: true
    property bool asSwitch: false

    readonly property T.AbstractButton button: control as T.AbstractButton
    property string elementType: (button?.autoExclusive || button?.action?.T.ActionGroup.group?.exclusive || button?.T.ButtonGroup.group?.exclusive)
        ? "radiobutton" : "checkbox"

    readonly property bool radio: elementType === "radiobutton"
    readonly property bool partial: button?.checkState === Qt.PartiallyChecked
    property bool on: button?.checked ?? false
    readonly property bool active: on || partial
    readonly property color ink: Kirigami.Theme.textColor
    readonly property bool hasIcon: drawIcon && !asSwitch && button !== null && button.display !== T.AbstractButton.TextOnly
        && (button.icon.name.length > 0 || button.icon.source.toString().length > 0)
    readonly property real boxWidth: asSwitch ? 40 : 18

    /** The desktop style's controls ask for these to place their text. */
    function pixelMetric(name: string): int {
        return name.endsWith("indicatorwidth") ? boxWidth : Kirigami.Units.smallSpacing * 2;
    }

    implicitWidth: boxWidth + (hasIcon ? iconItem.width + 2 * Kirigami.Units.smallSpacing : 0)
    implicitHeight: asSwitch ? 20 : 18
    opacity: button?.enabled ?? true ? 1 : 0.45

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window

    SwitchTrack {
        visible: root.asSwitch
        button: root.button
        position: root.active ? 1 : 0
    }
    Rectangle {
        id: box
        visible: !root.asSwitch
        x: root.control?.mirrored && root.hasIcon ? root.width - width : 0
        width: 18
        height: 18
        radius: root.radio ? 9 : 4
        color: root.active && !root.radio ? Kirigami.Theme.highlightColor : Qt.alpha(root.ink, root.button?.down ? 0.12 : root.button?.hovered ? 0.08 : 0.03)
        border.width: root.radio && root.active ? (root.button?.hovered ? 4 : 5) : root.active ? 0 : 1
        border.color: root.active ? Kirigami.Theme.highlightColor : Qt.alpha(root.ink, 0.6)

        Kirigami.Icon {
            anchors.fill: parent
            anchors.margins: 2
            visible: root.on && !root.partial && !root.radio
            source: "checkmark-symbolic"
            color: Kirigami.Theme.highlightedTextColor
            isMask: true
        }
    }
    Rectangle {
        visible: root.partial && !root.asSwitch
        anchors.centerIn: box
        width: 8
        height: 2
        radius: 1
        color: Kirigami.Theme.highlightedTextColor
    }
    Kirigami.Icon {
        id: iconItem
        visible: root.hasIcon
        anchors.verticalCenter: parent.verticalCenter
        x: root.control?.mirrored ? 0 : root.boxWidth + 2 * Kirigami.Units.smallSpacing
        width: visible ? (root.button.icon.width || Kirigami.Units.iconSizes.small) : 0
        height: visible ? (root.button.icon.height || Kirigami.Units.iconSizes.small) : 0
        source: root.button?.icon.name || root.button?.icon.source || ""
    }
}
