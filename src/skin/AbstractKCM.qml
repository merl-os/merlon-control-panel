/*
 * Takes the place of AbstractKCM.qml of KCMUtils, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2020 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2023 ivan tkachenko <me@ratijas.tk>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import "qrc:/qt/qml/org/plasmacenter/skin/original/kcmutils" as Original
import org.plasmacenter.skin

/**
 * KCMUtils' page for lists and grids, without its lines nor the darker backdrop it draws
 * behind them: in Windows 11 the whole page has the same background.
 */
Original.AbstractKCM {
    // The module's own code can see this id: it must not clash with the usual ones.
    id: skinnedPage

    Component.onCompleted: {
        SkinTools.hideSeparators(header);
        SkinTools.hideSeparators(footer);
        // KCMUtils' own backdrop. It cannot be told by its color, which is not set yet.
        for (const child of contentItem.children) {
            if (child instanceof Rectangle && child.children.length === 0) {
                child.opacity = 0;
                break;
            }
        }
        Qt.callLater(SkinTools.clearBackdrops, contentItem, 3);
    }
}
