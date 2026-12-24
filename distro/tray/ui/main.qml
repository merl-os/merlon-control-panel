/*
 * From main.qml of the system tray of Plasma, and changed for this one (LGPL-2.0-or-later).
 *
 * SPDX-FileCopyrightText: 2011 Marco Martin <mart@kde.org>
 * SPDX-FileCopyrightText: 2020 Konrad Materka <materka@gmail.com>
 * SPDX-FileCopyrightText: 2026 Nathaniel Krebs <areyoufeelingitnowmrkrebs@gmail.com>
 * SPDX-FileCopyrightText: 2026 The PlasmaCenter authors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
import QtQuick
import QtQuick.Layouts
import org.kde.draganddrop as DnD
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.plasmacenter.tray
import "qrc:/qt/qml/plasma/applet/org/kde/plasma/systemtray" as Original

/** Icons of what runs in the background: an arrow with the ones out of sight, and those in sight. */
ContainmentItem {
    id: root

    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical
    /**
     * Room for each drawing, which fills 4/5 of it: 16 pixels, like the network and the sound next
     * to it. The buttons of the applications are twice as big: they are what one looks for.
     */
    readonly property int iconBox: Plasmoid.configuration.iconSize
    /** What can be clicked. */
    readonly property int cellSize: iconBox + 12

    readonly property alias systemTrayState: systemTrayState
    readonly property alias hiddenLayout: popup.icons
    readonly property bool showsAll: Plasmoid.configuration.showAllItems

    Layout.minimumWidth: vertical ? 0 : row.implicitWidth
    Layout.maximumWidth: vertical ? Infinity : Layout.minimumWidth
    Layout.minimumHeight: vertical ? row.implicitHeight : 0
    Layout.maximumHeight: vertical ? Layout.minimumHeight : Infinity

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu of the taskbar", "Show All Icons")
            icon.name: "view-visible"
            checkable: true
            checked: root.showsAll
            onTriggered: checked => Plasmoid.configuration.showAllItems = checked
        }
    ]

    TrayFilter {
        id: taskbarIcons
        place: TrayFilter.Taskbar
        shownItems: Plasmoid.configuration.shownItems
        hiddenItems: Plasmoid.configuration.hiddenItems
        showAll: root.showsAll
        frozen: systemTrayState.expanded
    }
    component HiddenFilter: TrayFilter {
        place: TrayFilter.Popup
        shownItems: Plasmoid.configuration.shownItems
        hiddenItems: Plasmoid.configuration.hiddenItems
        showAll: root.showsAll
        frozen: systemTrayState.expanded
    }
    HiddenFilter {
        id: hiddenApplications
        group: TrayFilter.Applications
    }
    HiddenFilter {
        id: hiddenOfSystem
        group: TrayFilter.System
    }
    Component.onCompleted: {
        // Not with a binding, which loops: the model looks at the settings.
        for (const filter of [taskbarIcons, hiddenApplications, hiddenOfSystem]) {
            filter.sourceModel = Plasmoid.systemTrayModel;
        }
        // The widgets need their parent to exist before they do.
        shortcuts.active = true;
    }

    Connections {
        target: Plasmoid
        function onActivated(): void {
            systemTrayState.expanded = !systemTrayState.expanded;
        }
    }
    // A widget may open by itself, with its shortcut.
    Instantiator {
        id: shortcuts
        active: false
        model: Plasmoid.systemTrayModel
        delegate: Connections {
            required property var model
            required property int index
            target: model.applet ?? null
            ignoreUnknownSignals: true
            function onExpandedChanged(expanded: bool): void {
                if (expanded) {
                    systemTrayState.setActiveApplet(model.applet, index);
                }
            }
        }
    }

    Original.SystemTrayState {
        id: systemTrayState
    }

    MouseArea {
        anchors.fill: parent
        // What nobody wanted: it does not go on to the panel, which would switch desktops.
        onWheel: wheel => wheel.accepted = true

        DnD.DropArea {
            anchors.fill: parent
            preventStealing: true

            /** The widget that is being dragged, if it is one of those that go in here. */
            function widgetOf(event: var): string {
                if (!event.mimeData.formats.includes("text/x-plasmoidservicename")) {
                    return "";
                }
                const id = event.mimeData.getDataAsByteArray("text/x-plasmoidservicename");
                return Plasmoid.isSystemTrayApplet(id) ? id : "";
            }
            onDragEnter: event => {
                if (!widgetOf(event)) {
                    event.ignore();
                }
            }
            onDrop: event => {
                const id = widgetOf(event);
                if (!id) {
                    event.ignore();
                } else if (!Plasmoid.configuration.extraItems.includes(id)) {
                    Plasmoid.configuration.extraItems = Plasmoid.configuration.extraItems.concat([id]);
                }
            }
        }

        GridLayout {
            id: row
            anchors.fill: parent
            flow: root.vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
            columnSpacing: 0
            rowSpacing: 0

            // First, so that what is next to the clock never moves.
            Arrow {
                Layout.fillWidth: root.vertical
                Layout.fillHeight: !root.vertical
                visible: hiddenApplications.count + hiddenOfSystem.count > 0
            }
            GridView {
                id: taskbarView

                readonly property int cells: count

                Layout.fillWidth: root.vertical
                Layout.fillHeight: !root.vertical
                implicitWidth: root.vertical ? root.width : cells * root.cellSize
                implicitHeight: root.vertical ? cells * root.cellSize : root.height
                cellWidth: root.vertical ? Math.max(1, width) : root.cellSize
                cellHeight: root.vertical ? root.cellSize : Math.max(1, height)
                flow: root.vertical ? GridView.LeftToRight : GridView.TopToBottom
                interactive: false
                model: taskbarIcons
                delegate: CellLoader {
                    width: taskbarView.cellWidth
                    height: taskbarView.cellHeight
                    onTaskbar: true
                }
            }
        }
    }

    Timer {
        id: closing
        interval: 100
        onTriggered: systemTrayState.expanded = dialog.visible
    }
    PlasmaCore.AppletPopup {
        id: dialog

        objectName: "popupWindow"
        visualParent: root
        appletInterface: root
        popupDirection: switch (Plasmoid.location) {
        case PlasmaCore.Types.TopEdge:
            return Qt.BottomEdge;
        case PlasmaCore.Types.LeftEdge:
            return Qt.RightEdge;
        case PlasmaCore.Types.RightEdge:
            return Qt.LeftEdge;
        default:
            return Qt.TopEdge;
        }
        margin: (Plasmoid.containmentDisplayHints & PlasmaCore.Types.ContainmentPrefersFloatingApplets) ? Kirigami.Units.largeSpacing : 0
        floating: Plasmoid.location === PlasmaCore.Types.Desktop
        removeBorderStrategy: Plasmoid.location === PlasmaCore.Types.Floating ? PlasmaCore.AppletPopup.AtScreenEdges : PlasmaCore.AppletPopup.AtScreenEdges | PlasmaCore.AppletPopup.AtPanelEdges
        backgroundHints: (Plasmoid.containmentDisplayHints & PlasmaCore.Types.ContainmentPrefersOpaqueBackground) ? PlasmaCore.AppletPopup.SolidBackground : PlasmaCore.AppletPopup.StandardBackground
        hideOnWindowDeactivate: !Plasmoid.configuration.pin
        visible: systemTrayState.expanded
        onVisibleChanged: {
            if (!visible) {
                closing.restart();
            } else {
                requestActivate();
                popup.takeFocus();
            }
        }

        mainItem: Popup {
            id: popup

            applications: hiddenApplications
            ofSystem: hiddenOfSystem
            LayoutMirroring.enabled: Application.layoutDirection === Qt.RightToLeft
            LayoutMirroring.childrenInherit: true
            Keys.onEscapePressed: systemTrayState.expanded = false

            // Never seen. The widgets load what they show in here, inside the popup, so that it is
            // ready when they open.
            Item {
                id: preloadedStorage
                visible: false
            }
        }
    }
}
