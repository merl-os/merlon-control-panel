/*
 * Takes the place of ListSectionHeader.qml of Kirigami, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2019 Björn Feber <bfeber@protonmail.com>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** Title above a group of cards, as in our own pages: bold and without a line. */
QQC2.ItemDelegate {
    id: root

    property alias label: root.text
    default property alias _contents: row.data

    hoverEnabled: false
    activeFocusOnTab: false
    icon.width: Kirigami.Units.iconSizes.smallMedium
    icon.height: Kirigami.Units.iconSizes.smallMedium
    background: Item {}
    topPadding: 18
    bottomPadding: 6
    leftPadding: 2
    Accessible.role: Accessible.Heading

    contentItem: RowLayout {
        id: row
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Icon {
            implicitWidth: root.icon.width
            implicitHeight: root.icon.height
            source: root.icon.name.length > 0 ? root.icon.name : root.icon.source
            visible: valid
        }
        QQC2.Label {
            Layout.fillWidth: true
            text: root.text
            font.weight: Font.DemiBold
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }
}
