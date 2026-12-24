/*
 * From ExpandedRepresentation.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2016 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2020 Nate Graham <nate@kde.org>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid
import org.plasmacenter.tray
import "qrc:/qt/qml/plasma/applet/org/kde/plasma/systemtray" as Original

/** The icons that are out of sight or, once one of Plasma is chosen, what it has to show. */
Item {
    id: root

    required property TrayFilter applications
    required property TrayFilter ofSystem

    readonly property alias icons: icons
    readonly property Item applet: systemTrayState.activeApplet
    readonly property bool showsIcons: applet === null
    /** The icons, as many as there are; the widgets, with the room that they expect. */
    readonly property int iconsHeight: Math.min(heading.height + icons.contentHeight + 20, Kirigami.Units.gridUnit * 30)

    Layout.minimumWidth: showsIcons ? icons.implicitWidth : Kirigami.Units.gridUnit * 24
    Layout.minimumHeight: showsIcons ? iconsHeight : Kirigami.Units.gridUnit * 24
    Layout.maximumWidth: showsIcons ? Layout.minimumWidth : Kirigami.Units.gridUnit * 60
    Layout.maximumHeight: showsIcons ? Layout.minimumHeight : Kirigami.Units.gridUnit * 60

    function takeFocus(): void {
        (showsIcons ? icons : container).forceActiveFocus();
    }

    PlasmaExtras.PlasmoidHeading {
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }
        visible: !root.showsIcons
        height: heading.height + bottomPadding + container.headingHeight
    }
    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        RowLayout {
            id: heading
            Layout.fillWidth: true
            spacing: 2

            component HeadingButton: PlasmaComponents.ToolButton {
                display: PlasmaComponents.AbstractButton.IconOnly
                PlasmaComponents.ToolTip {
                    text: parent.text
                }
            }

            HeadingButton {
                visible: !root.showsIcons && root.applications.count + root.ofSystem.count > 0
                icon.name: mirrored ? "go-previous-symbolic-rtl" : "go-previous-symbolic"
                text: i18nc("@action:button", "Go Back")
                onClicked: {
                    if (root.applet?.backAction?.enabled) {
                        root.applet.backAction.trigger();
                    } else {
                        systemTrayState.setActiveApplet(null);
                    }
                }
            }
            Kirigami.Heading {
                Layout.fillWidth: true
                Layout.leftMargin: 8
                level: 3
                text: root.applet?.Plasmoid.title ?? i18nc("@title:window", "Hidden Icons")
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }
            Repeater {
                model: (root.applet?.Plasmoid.contextualActions ?? []).filter(action => !action.isSeparator && action.priority === PlasmaCore.Action.HighPriority)

                HeadingButton {
                    required property PlasmaCore.Action modelData

                    visible: modelData.visible
                    enabled: modelData.enabled
                    checkable: modelData.checkable
                    checked: modelData.checked
                    icon.name: modelData.icon.name
                    text: modelData.text
                    onClicked: modelData.trigger()
                }
            }
            HeadingButton {
                id: more

                readonly property var actions: (root.applet?.Plasmoid.contextualActions ?? []).filter(action => !action.isSeparator && action.visible && action.priority === PlasmaCore.Action.NormalPriority && action !== root.applet.Plasmoid.internalAction("configure"))

                visible: actions.length > 0
                icon.name: "application-menu"
                text: i18nc("@action:button", "More Actions")
                Accessible.role: Accessible.ButtonMenu
                onClicked: menu.openRelative()

                PlasmaExtras.Menu {
                    id: menu
                    visualParent: more
                    placement: PlasmaExtras.Menu.BottomPosedLeftAlignedPopup
                }
                Instantiator {
                    model: more.actions
                    delegate: PlasmaExtras.MenuItem {
                        required property PlasmaCore.Action modelData
                        action: modelData
                    }
                    onObjectAdded: (index, object) => menu.addMenuItem(object)
                    onObjectRemoved: (index, object) => menu.removeMenuItem(object)
                }
            }
            HeadingButton {
                readonly property PlasmaCore.Action settings: (root.applet?.Plasmoid ?? Plasmoid).internalAction("configure")

                visible: settings !== null
                icon.name: "configure"
                text: root.showsIcons ? i18nc("@action:button", "Choose the Icons of the Taskbar") : settings?.text ?? ""
                onClicked: settings.trigger()
            }
            HeadingButton {
                visible: !root.showsIcons
                checkable: true
                checked: Plasmoid.configuration.pin
                onToggled: Plasmoid.configuration.pin = checked
                icon.name: "window-pin"
                text: i18nc("@action:button", "Keep Open")
            }
        }
        HiddenIcons {
            id: icons
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.showsIcons
            applications: root.applications
            ofSystem: root.ofSystem
        }
        Original.PlasmoidPopupsContainer {
            id: container
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !root.showsIcons
            onVisibleChanged: {
                if (visible) {
                    forceActiveFocus();
                }
            }
        }
    }
    PlasmaExtras.PlasmoidHeading {
        anchors {
            bottom: parent.bottom
            left: parent.left
            right: parent.right
        }
        z: -1
        position: PlasmaComponents.ToolBar.Footer
        visible: container.appletHasFooter
        height: container.footerHeight
    }
}
