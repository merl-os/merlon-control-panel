/*
 * Takes the place of ScrollBar.qml of qqc2-desktop-style, and keeps parts of it (LGPL-3.0-only OR GPL-2.0-or-later).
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

/** Thin scroll bar that widens under the pointer, without a groove. */
T.ScrollBar {
    id: control

    readonly property bool wide: hovered || pressed

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: 3
    hoverEnabled: true
    minimumSize: 0.08
    interactive: !Kirigami.Settings.hasTransientTouchInput

    // Delayed, like the original: whether it is visible changes the size of the contents.
    Binding on visible {
        delayed: true
        restoreMode: Binding.RestoreBindingOrValue
        value: control.size < 1 && control.size > 0 && control.policy !== T.ScrollBar.AlwaysOff && control.parent !== null
    }

    contentItem: Item {
        implicitWidth: 8
        implicitHeight: 8

        Rectangle {
            readonly property real thickness: control.wide ? 6 : 3

            anchors.right: control.vertical ? parent.right : undefined
            anchors.bottom: control.vertical ? undefined : parent.bottom
            width: control.vertical ? thickness : parent.width
            height: control.vertical ? parent.height : thickness
            radius: thickness / 2
            color: Qt.alpha(Kirigami.Theme.textColor, control.pressed ? 0.65 : 0.45)

            Behavior on width {
                enabled: control.vertical && Kirigami.Units.shortDuration > 0
                NumberAnimation { duration: Kirigami.Units.shortDuration }
            }
        }
    }
}
