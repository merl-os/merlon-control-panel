/*
 * Takes the place of Slider.qml of qqc2-desktop-style, and keeps parts of it (LGPL-3.0-only OR GPL-2.0-or-later).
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

/** Windows 11 slider: thin track filled up to the handle, with small marks if it has steps. */
T.Slider {
    id: control

    readonly property color ink: Kirigami.Theme.textColor
    readonly property color accent: Kirigami.Theme.highlightColor
    readonly property real markStep: Kirigami.StyleHints.tickMarkStepSize < 0 ? 0 : Kirigami.StyleHints.tickMarkStepSize || stepSize
    readonly property int marks: markStep > 0 ? Math.round(Math.abs(to - from) / markStep) : 0
    // Too many would look like a second track.
    readonly property bool showsMarks: marks > 0 && marks <= 20

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitHandleWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitHandleHeight + topPadding + bottomPadding)
    hoverEnabled: true
    snapMode: T.Slider.SnapOnRelease
    opacity: enabled ? 1 : 0.45

    handle: Rectangle {
        x: control.leftPadding + (control.horizontal ? control.visualPosition * (control.availableWidth - width) : (control.availableWidth - width) / 2)
        y: control.topPadding + (control.horizontal ? (control.availableHeight - height) / 2 : control.visualPosition * (control.availableHeight - height))
        implicitWidth: 20
        implicitHeight: 20
        radius: 10
        color: Qt.tint(Kirigami.Theme.backgroundColor, Qt.alpha(control.ink, 0.12))
        border.width: 1
        border.color: control.visualFocus ? Kirigami.Theme.focusColor : Qt.alpha(control.ink, 0.15)

        Rectangle {
            anchors.centerIn: parent
            width: control.pressed ? 8 : control.hovered ? 14 : 11
            height: width
            radius: width / 2
            color: control.accent

            Behavior on width {
                enabled: Kirigami.Units.shortDuration > 0
                NumberAnimation { duration: Kirigami.Units.shortDuration }
            }
        }
    }

    background: Item {
        x: control.leftPadding
        y: control.topPadding
        implicitWidth: control.horizontal ? 200 : 20
        implicitHeight: control.horizontal ? (control.showsMarks ? 28 : 20) : 200
        width: control.availableWidth
        height: control.availableHeight

        Repeater {
            model: control.showsMarks ? control.marks + 1 : 0

            Rectangle {
                required property int index
                readonly property real position: index / control.marks

                x: control.horizontal ? 10 + position * (control.availableWidth - 20) : control.availableWidth / 2 - 11
                y: control.horizontal ? control.availableHeight / 2 + 8 : 10 + position * (control.availableHeight - 20)
                width: control.horizontal ? 1 : 4
                height: control.horizontal ? 4 : 1
                color: Qt.alpha(control.ink, 0.4)
            }
        }
        Rectangle {
            id: track
            x: control.horizontal ? 0 : (control.availableWidth - width) / 2
            y: control.horizontal ? (control.availableHeight - height) / 2 : 0
            width: control.horizontal ? control.availableWidth : 4
            height: control.horizontal ? 4 : control.availableHeight
            radius: 2
            color: Qt.alpha(control.ink, 0.35)

            Rectangle {
                readonly property real end: control.handle.x + control.handle.width / 2 - control.leftPadding

                x: control.horizontal && control.mirrored ? end : 0
                y: control.horizontal ? 0 : control.handle.y + control.handle.height / 2 - control.topPadding
                width: control.horizontal ? (control.mirrored ? parent.width - end : end) : 4
                height: control.horizontal ? 4 : parent.height - y
                radius: 2
                color: control.accent
            }
        }
    }

    WheelHandler {
        property real turned: 0

        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => {
            const before = control.value;
            turned += event.angleDelta.y || -event.angleDelta.x;
            for (; turned >= 120; turned -= 120) {
                control.increase();
            }
            for (; turned <= -120; turned += 120) {
                control.decrease();
            }
            if (control.value !== before) {
                control.moved();
            }
        }
    }
}
