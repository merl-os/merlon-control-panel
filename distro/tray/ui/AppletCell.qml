/*
 * From PlasmoidItem.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2015 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2022 ivan tkachenko <me@ratijas.tk>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.plasmoid
import org.plasmacenter.tray

/** A widget of Plasma, like the clipboard. It draws its own icon; here it gets its place. */
TrayCell {
    id: root

    readonly property Item applet: model.applet ?? null
    /** What it draws with, to give it the same weight as the rest. */
    property Kirigami.Icon drawing: null

    itemId: applet?.Plasmoid.pluginName ?? ""
    text: applet?.Plasmoid.title ?? ""
    mainText: applet && (onTaskbar || applet.toolTipMainText !== text) ? applet.toolTipMainText : ""
    subText: applet?.toolTipSubText ?? ""
    mainItem: applet?.toolTipItem ?? null
    textFormat: applet?.toolTipTextFormat ?? Text.AutoText
    opened: onTaskbar && systemTrayState.expanded && applet !== null && systemTrayState.activeApplet === applet
    active: !opened && (onTaskbar || mainText.length > 0 || subText.length > 0)
    iconWeight: drawing ? TrayIcons.weight(itemId, drawing.source ?? "") : 1

    onActivated: applet?.Plasmoid.activated()
    onClicked: mouse => {
        const area = pointerAreaOf(applet);
        if (area && mouse.button !== Qt.RightButton) {
            area.clicked(mouse);
        } else if (mouse.button === Qt.LeftButton) {
            activated(null);
        }
    }
    onPressed: mouse => {
        if (mouse.button === Qt.RightButton) {
            contextMenu(mouse);
        } else {
            // The signal has the name of a property, so its handler has to be called.
            pointerAreaOf(applet)?.onPressed(mouse);
        }
    }
    onContextMenu: {
        if (applet) {
            effectivePressed = false;
            Plasmoid.showPlasmoidMenu(applet, 0, inHiddenLayout ? applet.height : 0);
        }
    }
    onWheel: wheel => pointerAreaOf(applet)?.wheel(wheel)

    /** The one that covers the whole widget: what is clicked here has to be clicked there. */
    function pointerAreaOf(widget: Item): MouseArea {
        const item = widget?.compactRepresentationItem ?? widget?.fullRepresentationItem ?? null;
        if (!item || item instanceof MouseArea) {
            return item;
        }
        return item.children.find(child => child instanceof MouseArea && child.enabled && (child.anchors.fill === item || (child.x === 0 && child.y === 0 && child.width === item.width && child.height === item.height))) ?? null;
    }

    function iconOf(item: Item): Kirigami.Icon {
        if (!item || item instanceof Kirigami.Icon) {
            return item;
        }
        for (const child of item.children) {
            const found = child.visible ? iconOf(child) : null;
            if (found) {
                return found;
            }
        }
        return null;
    }
    function adoptIcon(): void {
        drawing = iconOf(applet?.compactRepresentationItem ?? null);
        if (drawing) {
            // Otherwise it is 16 or 22 pixels, and nothing in between.
            drawing.roundToIconSize = false;
        }
    }

    // Once the widget has finished with its own pieces.
    Timer {
        id: adoption
        interval: 0
        onTriggered: root.adoptIcon()
    }

    function preload(full: Item): void {
        if (full && full.parent === null) {
            full.width = popup.width;
            full.height = popup.height;
            full.parent = preloadedStorage;
        }
    }

    onAppletChanged: {
        if (applet) {
            applet.parent = iconContainer;
            applet.anchors.fill = iconContainer;
            applet.visible = true;
            preload(applet.fullRepresentationItem);
            adoption.restart();
        }
    }

    Connections {
        target: root.applet
        function onFullRepresentationItemChanged(): void {
            root.preload(root.applet.fullRepresentationItem);
        }
        function onCompactRepresentationItemChanged(): void {
            adoption.restart();
        }
        function onExpandedChanged(expanded: bool): void {
            if (expanded) {
                root.effectivePressed = false;
            }
        }
    }
    Connections {
        target: root.pointerAreaOf(root.applet)
        function onContainsPressChanged(): void {
            root.effectivePressed = target.containsPress;
        }
        function onPressAndHold(mouse: var): void {
            if (mouse.button === Qt.LeftButton) {
                root.contextMenu(mouse);
            }
        }
    }
    Binding {
        target: root.applet
        when: root.applet !== null
        property: "hideOnWindowDeactivate"
        value: !Plasmoid.configuration.pin
        restoreMode: Binding.RestoreBinding
    }
    Binding {
        target: root.applet?.compactRepresentationItem ?? null
        when: root.applet?.compactRepresentationItem && root.inHiddenLayout
        property: "activeFocusOnTab"
        value: false
        restoreMode: Binding.RestoreBinding
    }

    PlasmaComponents.BusyIndicator {
        parent: root.iconContainer
        anchors.fill: parent
        z: 999
        running: root.applet?.Plasmoid.busy ?? false
        visible: running
    }
}
