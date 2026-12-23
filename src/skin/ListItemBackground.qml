/*
 * Takes the place of DefaultListItemBackground.qml of qqc2-desktop-style, and keeps parts of it (LGPL-3.0-only OR GPL-2.0-or-later).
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
 * Background of list entries: a card each in full-width lists, and a rounded highlight
 * in side lists, menus and tables. Stands in for the desktop style's
 * DefaultListItemBackground.
 */
Item {
    id: root

    property T.ItemDelegate control
    readonly property bool highlight: control.highlighted || control.down
    readonly property bool focused: control.visualFocus || (control.activeFocus && control.focusReason === Qt.OtherFocusReason)
    readonly property color ink: Kirigami.Theme.textColor
    readonly property ListView view: control.ListView.view ?? control.parent?.ListView.view ?? null
    readonly property bool asCard: view !== null && view.orientation === ListView.Vertical && view.width >= 480
        && control.TableView.view === null && !inPopup(view)

    function inPopup(item: Item): bool {
        for (let current = item; current; current = current.parent) {
            if (String(current).startsWith("QQuickPopupItem")) {
                return true;
            }
        }
        return false;
    }

    Card {
        visible: root.asCard
        anchors.fill: parent
        anchors.leftMargin: -root.control.leftInset
        anchors.rightMargin: -root.control.rightInset
        anchors.topMargin: -root.control.topInset + 2
        anchors.bottomMargin: -root.control.bottomInset + 2
        hovered: root.control.hovered && root.control.hoverEnabled
        pressed: root.control.down
    }
    Rectangle {
        anchors.fill: parent
        anchors.margins: root.asCard ? -2 : 0
        radius: 4
        color: root.highlight ? Kirigami.Theme.highlightColor
            : !root.asCard && root.control.enabled && root.control.hovered && root.control.hoverEnabled ? Qt.alpha(root.ink, 0.07) : "transparent"
        border.width: root.focused ? 1 : 0
        border.color: Kirigami.Theme.focusColor
    }
}
