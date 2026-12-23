/*
 * Takes the place of AbstractApplicationHeader.qml of Kirigami, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2016 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.kirigami.templates as KT
import org.plasmacenter.skin

/** Bar with a module's buttons, blended with the page: no colour of its own, no line. */
KT.AbstractApplicationHeader {
    id: skinnedHeader

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window

    background: Item {}

    Component.onCompleted: SkinTools.hideSeparators(skinnedHeader)
}
