/*
 * Takes the place of SimpleKCM.qml of KCMUtils, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import org.kde.kirigami as Kirigami
import "qrc:/qt/qml/org/plasmacenter/skin/original/kcmutils" as Original
import org.plasmacenter.skin

/** KCMUtils' page for forms, without the line under its header and always with the same background. */
Original.SimpleKCM {
    id: skinnedPage

    // Some modules ask for the colors of lists for the whole page.
    background: Rectangle {
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        color: Kirigami.Theme.backgroundColor
    }

    Component.onCompleted: SkinTools.hideSeparators(header)
}
