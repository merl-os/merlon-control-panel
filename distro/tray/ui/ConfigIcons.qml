/*
 * From ConfigGeneral.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2013 Sebastian Kügler <sebas@kde.org>
 * SPDX-FileCopyrightText: 2019-2020 Konrad Materka <materka@gmail.com>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kcmutils as KCMUtils
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import org.plasmacenter.tray

/** All of them, with a switch: on the taskbar, or behind the arrow. */
KCMUtils.ScrollViewKCM {
    id: root

    property bool cfg_showAllItems
    property list<string> cfg_shownItems
    property list<string> cfg_hiddenItems
    property list<string> cfg_extraItems

    /** `list` with `id`, or without it. */
    function changed(list: var, id: string, included: bool): list<string> {
        const others = Array.from(list).filter(other => other !== id);
        return included ? others.concat([id]) : others;
    }
    function pin(id: string, pinned: bool, ofPlasma: bool): void {
        // It may be one that is not in here yet, like Bluetooth, which is in the quick settings.
        if (pinned && ofPlasma) {
            cfg_extraItems = changed(cfg_extraItems, id, true);
        }
        cfg_shownItems = changed(cfg_shownItems, id, pinned);
        // Only those that are shown unless told otherwise have to be remembered as taken out.
        cfg_hiddenItems = changed(cfg_hiddenItems, id, !pinned && TrayIcons.shownByDefault(id));
    }

    header: ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        QQC2.Switch {
            Layout.fillWidth: true
            Layout.leftMargin: Kirigami.Units.largeSpacing
            text: i18nc("@option:check", "Show all the icons in use on the taskbar")
            checked: root.cfg_showAllItems
            onToggled: root.cfg_showAllItems = checked
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.leftMargin: Kirigami.Units.largeSpacing
            Layout.rightMargin: Kirigami.Units.largeSpacing
            Layout.bottomMargin: Kirigami.Units.smallSpacing
            text: root.cfg_showAllItems ? i18nc("@info", "Only the applications with nothing to say stay behind the arrow.") : i18nc("@info", "Choose the ones that you want to see. The rest are behind the arrow, those of the system only while they are in use, and come out when they need you.")
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            opacity: 0.75
        }
    }

    view: ListView {
        id: list

        clip: true
        reuseItems: true
        model: TrayList {
            // Not with a binding, which loops.
            Component.onCompleted: sourceModel = Plasmoid.configSystemTrayModel
        }
        section.property: "itemType"
        section.delegate: Kirigami.ListSectionHeader {
            required property string section

            width: list.width
            text: section === "Plasmoid" ? i18nc("@title:group icons of the taskbar", "System") : i18nc("@title:group icons of the taskbar", "Applications")
        }
        delegate: QQC2.SwitchDelegate {
            required property var decoration
            required property string displayText
            required property string itemId
            required property string itemType

            width: list.width
            text: displayText
            enabled: !root.cfg_showAllItems && itemId.length > 0
            checked: root.cfg_showAllItems || TrayIcons.isPinned(itemId, root.cfg_shownItems, root.cfg_hiddenItems)
            onToggled: root.pin(itemId, checked, itemType === "Plasmoid")
            contentItem: RowLayout {
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    implicitWidth: 24
                    implicitHeight: 24
                    source: decoration
                }
                QQC2.Label {
                    Layout.fillWidth: true
                    text: displayText
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                }
            }
        }
    }
}
