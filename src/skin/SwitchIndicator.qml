/*
 * Takes the place of SwitchIndicator.qml of qqc2-desktop-style, and keeps parts of it (LGPL-3.0-only OR GPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2022 Tanbir Jishan <tantalising007@gmail.com>
 * SPDX-FileCopyrightText: 2017 The Qt Company Ltd.
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.plasmacenter.skin

/** Stands in for the desktop style's SwitchIndicator. */
Item {
    id: root

    property T.AbstractButton control
    /** Accepted from our FormLayout, for the same reason as in CheckIndicator. */
    property bool asSwitch: true

    implicitWidth: 40
    implicitHeight: 20
    opacity: control?.enabled ?? true ? 1 : 0.45

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window

    SwitchTrack {
        button: root.control
        position: root.control?.pressed ? (root.control as T.Switch)?.position ?? 0 : root.control?.checked ? 1 : 0
    }
}
