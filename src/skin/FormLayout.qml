/*
 * Takes the place of FormLayout.qml of Kirigami, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2022 ivan tkachenko <me@ratijas.tk>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/**
 * Stands in for Kirigami.FormLayout in the modules, drawing one Windows 11 card per
 * setting: title on the left and control on the right, or below when there are several.
 *
 * It takes the same children and attached properties (Kirigami.FormData) and offers the
 * same public properties. Children stay children of this item, as modules expect.
 */
Item {
    id: root

    property bool wideMode: width >= Kirigami.Units.gridUnit * 20
    /** Kept for compatibility: all our cards line up without it. */
    property list<Item> twinFormLayouts

    readonly property real sideMargin: width > 560 ? 24 : 0
    readonly property real cardWidth: Math.max(0, Math.min(width - 2 * sideMargin, 1000))
    readonly property real hPadding: 18
    readonly property real vPadding: 12
    readonly property real cardGap: 4

    /** One Row object per child, in the same order as the children. */
    property var rows: []
    /** Geometry of the cards: list of {y, height}. */
    property var cards: []
    property real neededWidth: 0

    implicitWidth: neededWidth
    implicitHeight: 0
    Layout.fillWidth: true
    Layout.preferredHeight: implicitHeight
    Accessible.role: Accessible.Form

    onWidthChanged: relayout()
    onVisibleChanged: relayout()
    onChildrenChanged: adoptChildren()
    Component.onCompleted: {
        adoptChildren();
        relayout();
    }

    function schedule(): void {
        Qt.callLater(root.relayout);
    }

    function adoptChildren(): void {
        const known = new Map(rows.map(row => [row.item, row]));
        const result = [];
        for (const child of children) {
            if (child === decoration || child instanceof Repeater) {
                continue;
            }
            result.push(known.get(child) ?? rowComponent.createObject(decoration, { item: child }));
            known.delete(child);
        }
        for (const stale of known.values()) {
            stale?.destroy();
        }
        rows = result;
        schedule();
    }

    /** Splits the visible rows into section titles, loose items and cards. */
    function groupRows(): list<var> {
        const groups = [];
        let current = null;
        for (const row of rows) {
            if (!row.item?.visible || (!row.hasTitle && !row.isSection && FormTools.isEmpty(row.item))) {
                continue;
            }
            if (row.isSection) {
                current = null;
                groups.push({ section: true, title: row, rows: [row] });
                continue;
            }
            const joins = current !== null && !row.hasTitle && !(row.item instanceof T.Button)
                && (current.title !== null || !startsCard(row.item, current));
            if (joins) {
                current.rows.push(row);
            } else {
                current = { section: false, title: row.hasTitle ? row : null, rows: [row] };
                groups.push(current);
            }
        }
        return groups;
    }

    /** Without a title of its own, tells apart a new setting from a detail of the previous one. */
    function startsCard(item: Item, previous: var): bool {
        if (FormTools.holdsRadio(item)) {
            return !previous.rows.some(row => FormTools.holdsRadio(row.item));
        }
        return FormTools.isToggle(item) && item.Layout.leftMargin <= 0;
    }

    function place(item: Item, x: real, y: real, width: real, height: real): void {
        item.x = Math.round(x);
        item.y = Math.round(y);
        item.width = Math.round(width);
        item.height = Math.ceil(height);
    }

    function heightOf(item: Item): real {
        if (item.Layout.preferredHeight > 0) {
            return item.Layout.preferredHeight;
        }
        return Math.max(item.implicitHeight, item.Layout.minimumHeight, 1);
    }

    function relayout(): void {
        // Hidden children report visible === false too, so there is nothing to measure.
        if (!visible || width <= 0) {
            return;
        }

        const left = sideMargin;
        const inner = cardWidth - 2 * hPadding;
        const newCards = [];
        let y = 0;
        let widest = 0;

        for (const row of rows) {
            row.titleVisible = false;
        }

        for (const group of groupRows()) {
            const first = group.rows[0].item;

            if (group.section) {
                const isLine = first instanceof Kirigami.Separator || first.implicitHeight <= 1;
                if (group.title.hasTitle) {
                    y += y > 0 ? 20 : 0;
                    group.title.placeTitle(left, y, cardWidth);
                    y += group.title.titleHeight + 6;
                } else {
                    y += y > 0 ? 12 : 0;
                }
                first.opacity = isLine ? 0 : 1;
                if (isLine) {
                    place(first, left, y, cardWidth, 1);
                } else {
                    place(first, left, y, cardWidth, heightOf(first));
                    y += first.height + cardGap;
                }
                continue;
            }

            const top = y;
            y += vPadding;
            const title = group.title;
            const single = group.rows.length === 1;
            // Texts below the control describe the setting: they go under the title.
            const described = title !== null && !single && !FormTools.holdsRadio(first)
                && group.rows.slice(1).every(row => row.item instanceof Text);
            const wanted = FormTools.controlWidth(first, inner);
            const titleWidth = title?.titleImplicitWidth ?? 0;
            const sideBySide = title !== null && (single || described) && wideMode && FormTools.fitsBeside(first, wanted, titleWidth, inner);
            widest = Math.max(widest, titleWidth + FormTools.preferredWidth(first) + 24);

            if (sideBySide) {
                FormTools.setTrailing(first, true);
                const textWidth = inner - wanted - 24;
                title.placeTitle(left + hPadding, y, textWidth);
                place(first, left + hPadding + inner - wanted, y, wanted, heightOf(first));
                let textHeight = title.titleHeight;
                for (const row of group.rows.slice(1)) {
                    place(row.item, left + hPadding, y + textHeight + 2, textWidth, heightOf(row.item));
                    textHeight += 2 + row.item.height;
                }
                const height = Math.max(textHeight, first.height, 24);
                const textTop = y + (height - textHeight) / 2;
                title.titleY = Math.round(textTop);
                let detailY = textTop + title.titleHeight + 2;
                for (const row of group.rows.slice(1)) {
                    row.item.y = Math.round(detailY);
                    detailY += row.item.height + 2;
                }
                first.y = Math.round(y + (height - first.height) / 2);
                y += height;
            } else {
                if (title !== null) {
                    title.placeTitle(left + hPadding, y, inner);
                    y += title.titleHeight + 8;
                }
                // A list of switches lines up on the right; mixed contents, on the left.
                const switches = group.rows.every(row => FormTools.isToggle(row.item) && row.item.text.length > 0 && row.item.Layout.leftMargin <= 0);
                for (const [index, row] of group.rows.entries()) {
                    const item = row.item;
                    const indent = Math.max(0, item.Layout.leftMargin);
                    FormTools.setTrailing(item, switches);
                    const fills = switches || item.Layout.fillWidth || item instanceof Text || FormTools.holdsRadio(item);
                    const available = inner - indent;
                    const itemWidth = fills ? Math.min(available, item.Layout.maximumWidth) : Math.min(FormTools.preferredWidth(item), available);
                    y += index > 0 ? 6 : 0;
                    place(item, left + hPadding + indent, y, itemWidth, heightOf(item));
                    y += item.height;
                    widest = Math.max(widest, FormTools.preferredWidth(item) + indent);
                }
                if (single && title === null) {
                    // Same height as the cards that have a title.
                    const missing = 24 - (y - top - vPadding);
                    if (missing > 0) {
                        first.y += Math.round(missing / 2);
                        y += missing;
                    }
                }
            }
            y += vPadding;
            newCards.push({ y: top, height: y - top });
            y += cardGap;
        }

        cards = newCards;
        neededWidth = widest + 2 * hPadding;
        implicitHeight = Math.ceil(y);
    }

    Item {
        id: decoration
        z: -1
        width: root.width
        height: root.height

        Repeater {
            model: root.cards

            Card {
                required property var modelData

                x: root.sideMargin
                y: modelData.y
                width: root.cardWidth
                height: modelData.height
            }
        }
    }

    Component {
        id: rowComponent

        /** What we need to know about one child, plus its title. */
        Item {
            id: row

            required property Item item
            readonly property string label: item?.Kirigami.FormData.label ?? ""
            readonly property bool hasTitle: label.length > 0
            readonly property bool isSection: item?.Kirigami.FormData.isSection ?? false
            readonly property Item buddy: item?.Kirigami.FormData.buddyFor ?? null
            readonly property real titleImplicitWidth: hasTitle ? measure.implicitWidth : 0
            readonly property real titleHeight: hasTitle ? title.implicitHeight : 0
            property alias titleVisible: title.visible
            property alias titleY: title.y

            function placeTitle(x: real, y: real, width: real): void {
                title.x = Math.round(x);
                title.y = Math.round(y);
                title.width = width;
                title.visible = hasTitle;
            }

            onLabelChanged: root.schedule()
            onIsSectionChanged: root.schedule()
            onItemChanged: {
                // The module has destroyed it.
                if (!item) {
                    root.schedule();
                }
            }

            QQC2.Label {
                id: title

                enabled: (row.buddy ?? row.item)?.enabled ?? true
                wrapMode: Text.Wrap
                font.weight: row.isSection ? Font.DemiBold : Font.Normal
                text: Kirigami.MnemonicData.richTextLabel
                Accessible.name: Kirigami.MnemonicData.plainTextLabel
                onImplicitHeightChanged: root.schedule()

                Kirigami.MnemonicData.enabled: {
                    const buddy = row.buddy;
                    if (buddy?.enabled && buddy.visible && buddy.activeFocusOnTab) {
                        const own = buddy.Kirigami.MnemonicData;
                        return !own.label || !own.enabled;
                    }
                    return false;
                }
                Kirigami.MnemonicData.controlType: Kirigami.MnemonicData.FormLabel
                Kirigami.MnemonicData.label: FormTools.cleanTitle(row.label)

                Shortcut {
                    sequence: title.Kirigami.MnemonicData.sequence
                    onActivated: {
                        if (row.buddy instanceof T.AbstractButton) {
                            row.buddy.animateClick();
                        } else {
                            row.buddy?.forceActiveFocus(Qt.ShortcutFocusReason);
                        }
                    }
                }
            }
            Text {
                id: measure
                visible: false
                font: title.font
                text: title.text
            }
            Connections {
                target: row.item
                ignoreUnknownSignals: true
                function onVisibleChanged(): void { root.schedule(); }
                function onImplicitWidthChanged(): void { root.schedule(); }
                function onImplicitHeightChanged(): void { root.schedule(); }
            }
            Connections {
                target: row.item?.Layout ?? null
                function onPreferredWidthChanged(): void { root.schedule(); }
                function onPreferredHeightChanged(): void { root.schedule(); }
                function onMinimumWidthChanged(): void { root.schedule(); }
                function onMinimumHeightChanged(): void { root.schedule(); }
                function onMaximumWidthChanged(): void { root.schedule(); }
                function onFillWidthChanged(): void { root.schedule(); }
                function onLeftMarginChanged(): void { root.schedule(); }
            }
            Component.onCompleted: {
                if (item && "labelledBy" in item.Accessible) {
                    item.Accessible.labelledBy = title;
                }
            }
        }
    }
}
