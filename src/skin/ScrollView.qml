/*
 * Takes the place of ScrollView.qml of KCMUtils, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2018 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2023 ivan tkachenko <me@ratijas.tk>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls as QQC2
import "qrc:/qt/qml/org/plasmacenter/skin/original/kcmutils" as Original

/** KCMUtils' list container, aligned with our cards. */
Original.ScrollView {
    // Not "root": KCMUtils' own code uses that name for the page this is in.
    id: skinnedScroll

    readonly property real __sideMargin: !framedView && width > 560 ? 24 : 0

    // Room for the scroll bar, which goes over the margin.
    rightPadding: __sideMargin > 0 ? __sideMargin : (background?.visible ? (background.rightPadding ?? 0) : 0) + (QQC2.ScrollBar.vertical.visible ? QQC2.ScrollBar.vertical.width : 0)
    leftPadding: __sideMargin > 0 ? __sideMargin : background?.visible ? (background.leftPadding ?? 0) : 0
}
