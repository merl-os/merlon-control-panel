/*
 * From CompactApplet.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2011 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

/** Plasma puts in here the icon of each widget. What it opens goes to the popup of the tray. */
Item {
    id: root

    property Item compactRepresentation
    property Item fullRepresentation
    property PlasmoidItem plasmoidItem

    objectName: "org.kde.desktop-CompactApplet"
    anchors.fill: parent
    onCompactRepresentationChanged: {
        if (compactRepresentation) {
            compactRepresentation.parent = root;
            compactRepresentation.anchors.fill = root;
            compactRepresentation.visible = true;
        }
    }
}
