/*
 * From BackgroundAppItem.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2016 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2025 David Redondo <kde@david-redondo.de>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid
import org.plasmacenter.tray

/** A sandboxed application that runs in the background without an icon of its own. */
TrayCell {
    id: root

    itemId: model.itemId ?? ""
    text: model.name ?? ""
    mainText: onTaskbar ? text : ""
    subText: model.message ?? ""
    textFormat: Text.AutoText
    active: onTaskbar || subText.length > 0
    iconWeight: TrayIcons.weight(itemId, model.icon ?? "")

    Kirigami.Icon {
        parent: root.iconContainer
        anchors.fill: parent
        roundToIconSize: false
        source: root.model.icon ?? ""
        active: root.containsMouse
    }

    /** Runs `action` with its place in the model that knows about these applications. */
    function withSource(action: var): void {
        let place = root.parent.GridView.view.model.index(index, 0);
        while (place.valid && typeof place.model.mapToSource === "function") {
            place = place.model.mapToSource(place);
        }
        action(place.model, place);
    }

    onActivated: withSource((source, place) => source.openBackgroundApp(place))
    onContextMenu: mouse => menu.open(Plasmoid.popupPosition(root, mouse?.x ?? width / 2, mouse?.y ?? height / 2))
    onClicked: mouse => {
        if (mouse.button === Qt.LeftButton) {
            activated(Plasmoid.popupPosition(root, mouse.x, mouse.y));
        } else if (mouse.button === Qt.RightButton) {
            contextMenu(mouse);
        }
    }

    PlasmaExtras.Menu {
        id: menu

        PlasmaExtras.MenuItem {
            text: i18nc("@action:inmenu", "Quit %1", root.text)
            icon: "application-exit"
            onClicked: root.withSource((source, place) => source.stopBackgroundApp(place))
        }
    }
}
