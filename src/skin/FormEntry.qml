/*
 * Takes the place of FormEntry.qml of Kirigami, and keeps parts of it (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2025-2026 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.kirigami.forms.private.templates as FT
import org.plasmacenter.skin

/**
 * Stands in for Kirigami's FormEntry. Title and description on the left, control on the
 * right; radio buttons and wide contents go below the title.
 */
FT.FormEntry {
    id: root

    // Set by FormGroup, which draws the cards.
    property bool startsCard: true
    property bool endsCard: true
    readonly property bool radio: FormTools.holdsRadio(contentItem) || buddy instanceof T.RadioButton
    readonly property bool joinsPrevious: title.length === 0 && radio

    readonly property real __textLabelWidth: 0
    readonly property Item buddy: contentItem?.Kirigami.FormData.buddyFor ?? contentItem
    readonly property bool hasTitle: title.length > 0
    readonly property bool toggles: FormTools.isToggle(contentItem)
    readonly property real sidePadding: 18
    readonly property real room: Math.max(0, width - 2 * sidePadding - leading.space - trailing.space)
    readonly property real wanted: contentItem ? FormTools.controlWidth(contentItem, room) : 0
    readonly property bool beside: hasTitle && !fullWidth && contentItem !== null
        && !radio && FormTools.fitsBeside(contentItem, wanted, titleLabel.implicitWidth, room)
    readonly property real topSpace: startsCard ? 12 : 3
    readonly property real bottomSpace: endsCard ? 12 : 3
    readonly property real bodyHeight: Math.max(24, leading.height, trailing.height,
        beside ? Math.max(titleHeight + detailHeight, holder.height) : titleHeight + (hasTitle ? 6 : 0) + holder.height + detailHeight)
    readonly property real titleHeight: hasTitle ? titleLabel.implicitHeight : 0
    readonly property real detailHeight: detail.visible ? detail.implicitHeight + 2 : 0
    readonly property real textX: sidePadding + leading.space
    readonly property real textWidth: beside ? room - holder.width - 24 : room
    readonly property real textTop: topSpace + (beside ? Math.round((bodyHeight - titleHeight - detailHeight) / 2) : 0)

    Layout.fillWidth: true
    implicitWidth: 2 * sidePadding + leading.space + trailing.space
        + (contentItem ? FormTools.preferredWidth(contentItem) : 0) + (beside ? Math.min(titleLabel.implicitWidth, 200) + 24 : 0)
    implicitHeight: topSpace + bodyHeight + bottomSpace
    hovered: hover.hovered

    onJoinsPreviousChanged: parent?.parent?.schedule?.()
    onVisibleChanged: parent?.parent?.schedule?.()
    onContentItemChanged: FormTools.setTrailing(contentItem, true)
    Component.onCompleted: FormTools.setTrailing(contentItem, true)

    HoverHandler {
        id: hover
        enabled: root.clickEnabled
    }
    // Behind the control, so that it only gets the clicks around it.
    TapHandler {
        enabled: root.clickEnabled
        onTapped: {
            const buddy = root.buddy;
            buddy?.forceActiveFocus(Qt.MouseFocusReason);
            if (buddy instanceof T.AbstractButton) {
                buddy.animateClick();
            } else if (buddy instanceof T.ComboBox) {
                buddy.popup.open();
            }
            root.clicked();
        }
    }
    Rectangle {
        anchors.fill: parent
        radius: 4
        color: Qt.alpha(Kirigami.Theme.textColor, 0.035)
        visible: hover.hovered
    }

    RowLayout {
        id: leading
        readonly property real space: visible ? implicitWidth + 14 : 0
        x: root.sidePadding
        y: root.topSpace + Math.round((root.bodyHeight - height) / 2)
        visible: children.some(child => child.visible)
        children: root.leadingItems
    }
    QQC2.Label {
        id: titleLabel
        x: root.textX
        y: root.textTop
        width: root.textWidth
        visible: root.hasTitle
        enabled: root.buddy?.enabled ?? true
        wrapMode: Text.Wrap
        text: Kirigami.MnemonicData.richTextLabel
        Accessible.name: Kirigami.MnemonicData.plainTextLabel
        Accessible.labelFor: root.contentItem

        Kirigami.MnemonicData.enabled: {
            const buddy = root.buddy;
            if (buddy?.enabled && buddy.visible && buddy.activeFocusOnTab) {
                const own = buddy.Kirigami.MnemonicData;
                return !own.label || !own.enabled;
            }
            return false;
        }
        Kirigami.MnemonicData.controlType: Kirigami.MnemonicData.FormLabel
        Kirigami.MnemonicData.label: FormTools.cleanTitle(root.title ?? "")
    }
    QQC2.Label {
        id: detail
        x: root.textX
        // Below the title when the control is beside it; otherwise, below the control.
        y: root.beside ? root.textTop + root.titleHeight + 2 : holder.y + holder.height + 2
        width: root.textWidth
        // Under the text of a radio button, not under its circle.
        leftPadding: root.radio ? 26 : 0
        visible: text.length > 0
        text: root.subtitle
        font: Kirigami.Theme.smallFont
        opacity: 0.7
        wrapMode: Text.Wrap
        onLinkActivated: link => Qt.openUrlExternally(link)

        HoverHandler {
            cursorShape: parent.hoveredLink.length > 0 ? Qt.PointingHandCursor : Qt.ArrowCursor
        }
    }
    T.Control {
        id: holder

        readonly property bool fills: root.fullWidth || root.toggles || root.radio || (root.contentItem?.Layout.fillWidth ?? false)

        x: root.beside ? root.width - root.sidePadding - trailing.space - width : root.sidePadding + leading.space
        y: root.topSpace + (root.beside || (!root.hasTitle && root.subtitle.length === 0) ? Math.round((root.bodyHeight - height) / 2)
                            : root.hasTitle ? root.titleHeight + 6 : 0)
        width: root.beside ? root.wanted : fills ? root.room : Math.min(root.wanted, root.room)
        implicitHeight: {
            const item = root.contentItem;
            return !item ? 0 : item.Layout.preferredHeight > 0 ? item.Layout.preferredHeight : Math.max(item.implicitHeight, item.Layout.minimumHeight);
        }
        contentItem: root.contentItem
    }
    RowLayout {
        id: trailing
        readonly property real space: visible ? implicitWidth + 12 : 0
        x: root.width - root.sidePadding - width
        y: root.topSpace + Math.round((root.bodyHeight - height) / 2)
        visible: children.some(child => child.visible)
        children: root.trailingItems
    }
}
