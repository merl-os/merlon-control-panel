/*
 * Takes the place of FormGroup.qml of Kirigami, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2025-2026 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami.forms.private.templates as FT
import org.plasmacenter.skin

/** Stands in for Kirigami's FormGroup: a title and one card per setting. */
FT.FormGroup {
    id: root

    default property alias entries: layout.data
    readonly property real __maxTextLabelWidth: 0
    property real __assignedWidthForLabels: 0

    /** Geometry of the cards: list of {y, height}. */
    property var cards: []

    Layout.fillWidth: true
    Layout.topMargin: title.length > 0 && y > 0 ? 16 : 0
    implicitWidth: layout.implicitWidth
    implicitHeight: layout.y + layout.implicitHeight

    function schedule(): void {
        Qt.callLater(root.updateCards);
    }

    function updateCards(): void {
        const entries = layout.children.filter(child => child.visible && child.height > 0);
        const result = [];
        for (const [index, entry] of entries.entries()) {
            const starts = index === 0 || !(entry.joinsPrevious ?? false);
            if ("startsCard" in entry) {
                entry.startsCard = starts;
                entry.endsCard = !(entries[index + 1]?.joinsPrevious ?? false);
                entry.Layout.topMargin = starts && index > 0 ? 4 : 0;
            }
            if (starts) {
                result.push({ y: entry.y, height: entry.height });
            } else {
                const card = result[result.length - 1];
                card.height = entry.y + entry.height - card.y;
            }
        }
        cards = result;
    }

    QQC2.Label {
        id: heading
        width: root.width
        visible: root.title.length > 0
        text: root.title
        font.weight: Font.DemiBold
        wrapMode: Text.Wrap
        Accessible.role: Accessible.Heading
    }
    Repeater {
        model: root.cards

        Card {
            required property var modelData

            y: layout.y + modelData.y
            width: root.width
            height: modelData.height
        }
    }
    ColumnLayout {
        id: layout
        y: heading.visible ? heading.height + 6 : 0
        width: root.width
        spacing: 0
        onChildrenChanged: root.schedule()
        onImplicitHeightChanged: root.schedule()
        onHeightChanged: root.schedule()
    }
}
