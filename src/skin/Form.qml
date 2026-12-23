/*
 * Takes the place of Form.qml of Kirigami, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2026 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/** Stands in for Kirigami's Form: left-aligned groups of cards as wide as our pages. */
Item {
    id: root

    default property alias entries: layout.data
    property bool __collapsed: width < Kirigami.Units.gridUnit * 20
    readonly property bool wideMode: !__collapsed
    readonly property real sideMargin: width > 560 ? 24 : 0

    implicitWidth: layout.implicitWidth
    implicitHeight: layout.implicitHeight
    Accessible.role: Accessible.Form

    ColumnLayout {
        id: layout
        x: root.sideMargin
        width: Math.max(0, Math.min(root.width - 2 * root.sideMargin, 1000))
        spacing: 4
        Component.onCompleted: SkinTools.hideSeparators(layout)
    }
}
