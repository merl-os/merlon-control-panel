/*
 * From StatusNotifierItem.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2016 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.plasmacenter.tray

/** The icon that an application puts in the tray. */
TrayCell {
    id: root

    readonly property var drawing: {
        const urgentIcon = status === PlasmaCore.Types.NeedsAttentionStatus ? model.AttentionIcon || model.AttentionIconName : undefined;
        return TrayIcons.resolve(urgentIcon || model.Icon || model.IconName || "", model.IconName ?? "", itemId, model.DataEngineSource ?? "");
    }

    itemId: model.Id ?? ""
    // Some say their name only in the tooltip, and as a title, their identifier.
    text: (model.Title !== itemId && model.Title) || model.ToolTipTitle || itemId
    mainText: onTaskbar ? model.ToolTipTitle || text : model.ToolTipTitle !== text ? model.ToolTipTitle ?? "" : ""
    subText: model.ToolTipSubTitle ?? ""
    textFormat: Text.AutoText
    active: onTaskbar || mainText.length > 0 || subText.length > 0
    iconWeight: TrayIcons.weight(itemId, drawing)

    Kirigami.Icon {
        parent: root.iconContainer
        anchors.fill: parent
        roundToIconSize: false
        animated: false
        source: root.drawing
        active: root.containsMouse
        // Many are white, whatever the color of the taskbar is.
        isMask: TrayIcons.plain(root.drawing)
        color: isMask ? Kirigami.Theme.textColor : "transparent"
    }

    onActivated: pos => {
        if (model.ItemIsMenu) {
            Plasmoid.openContextMenu(model.DataEngineSource, pos, root);
        } else {
            Plasmoid.activate(model.DataEngineSource, pos, root);
        }
    }
    onContextMenu: mouse => Plasmoid.openContextMenu(model.DataEngineSource, Plasmoid.popupPosition(root, mouse?.x ?? width / 2, mouse?.y ?? height / 2), root)
    onClicked: mouse => {
        const pos = Plasmoid.popupPosition(root, mouse.x, mouse.y);
        switch (mouse.button) {
        case Qt.LeftButton:
            activated(pos);
            break;
        case Qt.RightButton:
            Plasmoid.openContextMenu(model.DataEngineSource, pos, root);
            break;
        case Qt.MiddleButton:
            Plasmoid.secondaryActivate(model.DataEngineSource, pos);
            break;
        }
    }
    onWheel: wheel => {
        // Some applications do not expect a zero.
        if (wheel.angleDelta.y !== 0) {
            Plasmoid.scroll(model.DataEngineSource, wheel.angleDelta.y, "vertical");
        }
        if (wheel.angleDelta.x !== 0) {
            Plasmoid.scroll(model.DataEngineSource, wheel.angleDelta.x, "horizontal");
        }
    }
}
