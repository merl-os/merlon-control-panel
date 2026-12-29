pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import org.kde.coreaddons as KCoreAddons
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.components as KirigamiComponents
import org.kde.ksvg as KSvg
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.private.sessions as Sessions

/** What opens from the button: search on top, pinned and recent things, and the account below. */
Item {
    id: root

    required property var menu
    property bool showingAll: false
    readonly property bool searching: search.text.length > 0
    readonly property int sideMargin: 30

    Layout.minimumWidth: 480
    Layout.minimumHeight: 420
    Layout.preferredWidth: 640
    Layout.preferredHeight: Math.min(720, Screen.desktopAvailableHeight - 60)
    focus: true

    function reset(): void {
        search.clear();
        showingAll = false;
        search.forceActiveFocus();
    }

    /** Opens an entry of any of Plasma's models and closes the menu, as those say when to. */
    function open(model: var, row: int): void {
        if (model.trigger(row, "", null)) {
            menu.expanded = false;
        }
    }

    function findAllApps(): void {
        const models = menu.rootModel;
        for (let i = 0; i < models.count; ++i) {
            const candidate = models.modelForRow(i);
            if (candidate?.description === "KICKER_ALL_MODEL") {
                allApps.model = candidate;
                return;
            }
        }
    }

    Component.onCompleted: {
        menu.rootModel.refresh();
        findAllApps();
        reset();
    }

    Connections {
        target: root.menu
        function onExpandedChanged(): void {
            if (root.menu.expanded) {
                root.reset();
            }
        }
    }
    Connections {
        target: root.menu.rootModel
        function onCountChanged(): void {
            root.findAllApps();
        }
    }
    Binding {
        target: root.menu.runnerModel
        property: "query"
        value: search.text
    }

    KCoreAddons.KUser {
        id: user
    }
    Sessions.SessionManagement {
        id: session
    }
    ItemMenu {
        id: itemMenu
        favorites: root.menu.rootModel.favoritesModel
        onDone: root.menu.expanded = false
    }

    Keys.onEscapePressed: {
        if (searching) {
            search.clear();
        } else if (showingAll) {
            showingAll = false;
        } else {
            menu.expanded = false;
        }
    }

    PlasmaComponents.TextField {
        id: search
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
            topMargin: 24
            leftMargin: root.sideMargin
            rightMargin: root.sideMargin
        }
        implicitHeight: 36
        leftPadding: 44
        rightPadding: 16
        focus: true
        placeholderText: i18nc("@info:placeholder", "Search for apps, settings, and documents")
        background: Rectangle {
            radius: height / 2
            color: Kirigami.Theme.backgroundColor
            Kirigami.Theme.inherit: false
            Kirigami.Theme.colorSet: Kirigami.Theme.View
            border.width: search.activeFocus ? 2 : 1
            border.color: search.activeFocus ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, 0.15)

            Kirigami.Icon {
                anchors {
                    left: parent.left
                    leftMargin: 14
                    verticalCenter: parent.verticalCenter
                }
                width: 20
                height: 20
                roundToIconSize: false
                source: "search-symbolic"
                color: Kirigami.Theme.textColor
                isMask: true
            }
        }
        onAccepted: {
            if (root.searching && results.count > 0) {
                root.open(results.model, Math.max(0, results.currentIndex));
            }
        }
        Keys.onDownPressed: {
            if (root.searching) {
                results.incrementCurrentIndex();
            } else {
                (root.showingAll ? allApps : pinned).forceActiveFocus();
            }
        }
        Keys.onUpPressed: results.decrementCurrentIndex()
    }

    // Pinned and recent.
    Item {
        anchors {
            top: search.bottom
            bottom: footer.top
            left: parent.left
            right: parent.right
            topMargin: 20
            leftMargin: root.sideMargin
            rightMargin: root.sideMargin
        }
        visible: !root.searching && !root.showingAll

        SectionTitle {
            id: pinnedTitle
            width: parent.width
            text: i18nc("@title:group applications pinned to the menu", "Pinned")
            action: i18nc("@action:button all applications", "All apps")
            actionIcon: "go-next-symbolic"
            onTriggered: root.showingAll = true
        }
        GridView {
            id: pinned

            readonly property int columns: Math.max(4, Math.floor(width / 96))

            anchors {
                top: pinnedTitle.bottom
                topMargin: 8
            }
            width: parent.width
            height: Math.min(contentHeight, cellHeight * Math.max(2, Math.floor((parent.height - 250) / cellHeight)))
            cellWidth: Math.floor(width / columns)
            cellHeight: 84
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            model: root.menu.rootModel.favoritesModel
            currentIndex: activeFocus ? 0 : -1
            onActiveFocusChanged: currentIndex = activeFocus ? 0 : -1
            Keys.onReturnPressed: root.open(model, currentIndex)
            PlasmaComponents.ScrollBar.vertical: PlasmaComponents.ScrollBar {
                visible: pinned.contentHeight > pinned.height
            }

            delegate: AppTile {
                width: pinned.cellWidth
                height: pinned.cellHeight
                highlighted: GridView.isCurrentItem
                onClicked: root.open(pinned.model, index)
                onMenuRequested: position => itemMenu.show(this, position, pinned.model, index, model)
            }
        }

        SectionTitle {
            id: recentTitle
            anchors {
                top: pinned.bottom
                topMargin: 20
            }
            width: parent.width
            text: i18nc("@title:group recently used files and applications", "Recommended")
        }
        GridView {
            id: recent
            anchors {
                top: recentTitle.bottom
                topMargin: 8
                bottom: parent.bottom
            }
            width: parent.width
            // Whole rows only: this one does not scroll.
            clip: true
            interactive: false
            cellWidth: Math.floor(width / 2)
            cellHeight: Math.max(54, Math.floor(height / Math.max(1, Math.floor(height / 54))))
            model: root.menu.recentModel
            delegate: MenuRow {
                width: recent.cellWidth
                height: Math.min(54, recent.cellHeight)
                visible: y + height <= recent.height
                iconSize: 32
                onClicked: root.open(recent.model, index)
                onMenuRequested: position => itemMenu.show(this, position, recent.model, index, model)
            }
        }
        PlasmaComponents.Label {
            anchors {
                top: recentTitle.bottom
                topMargin: 12
            }
            width: parent.width
            visible: recent.count === 0
            wrapMode: Text.Wrap
            opacity: 0.7
            text: i18nc("@info", "The files and apps that you use will appear here.")
        }
    }

    // All the applications, by letter.
    Item {
        anchors {
            top: search.bottom
            bottom: footer.top
            left: parent.left
            right: parent.right
            topMargin: 20
            leftMargin: root.sideMargin
            rightMargin: root.sideMargin - 12
        }
        visible: !root.searching && root.showingAll

        SectionTitle {
            id: allTitle
            width: parent.width - 12
            text: i18nc("@title:group", "All apps")
            action: i18nc("@action:button", "Back")
            actionIcon: "go-previous-symbolic"
            actionIconFirst: true
            onTriggered: root.showingAll = false
        }
        PlasmaComponents.ScrollView {
            anchors {
                top: allTitle.bottom
                topMargin: 8
                bottom: parent.bottom
                left: parent.left
                right: parent.right
            }
            ListView {
                id: allApps
                clip: true
                // A view points to its first row when it gets its model.
                onModelChanged: currentIndex = -1
                onCountChanged: currentIndex = activeFocus ? 0 : -1
                onActiveFocusChanged: currentIndex = activeFocus ? 0 : -1
                Keys.onReturnPressed: root.open(model, currentIndex)
                section.property: "group"
                section.delegate: PlasmaComponents.Label {
                    required property string section
                    width: ListView.view.width
                    height: 36
                    leftPadding: 12
                    verticalAlignment: Text.AlignVCenter
                    font.weight: Font.DemiBold
                    text: section
                }
                delegate: MenuRow {
                    width: ListView.view.width - 12
                    highlighted: ListView.isCurrentItem
                    onClicked: root.open(allApps.model, index)
                    onMenuRequested: position => itemMenu.show(this, position, allApps.model, index, model)
                }
            }
        }
    }

    PlasmaComponents.ScrollView {
        anchors {
            top: search.bottom
            bottom: footer.top
            left: parent.left
            right: parent.right
            topMargin: 16
            leftMargin: root.sideMargin
            rightMargin: root.sideMargin - 12
        }
        visible: root.searching

        ListView {
            id: results
            clip: true
            model: root.searching && root.menu.runnerModel.count > 0 ? root.menu.runnerModel.modelForRow(0) : null
            onCountChanged: currentIndex = 0
            section.property: "group"
            section.delegate: PlasmaComponents.Label {
                required property string section
                width: ListView.view.width
                height: 32
                leftPadding: 12
                verticalAlignment: Text.AlignVCenter
                font.weight: Font.DemiBold
                text: section
            }
            delegate: MenuRow {
                width: ListView.view.width - 12
                height: 44
                iconSize: 28
                highlighted: ListView.isCurrentItem
                onClicked: root.open(results.model, index)
                onMenuRequested: position => itemMenu.show(this, position, results.model, index, model)
            }
        }
    }
    PlasmaExtras.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - 4 * root.sideMargin
        visible: root.searching && results.count === 0 && !root.menu.runnerModel.querying
        iconName: "search-symbolic"
        text: i18nc("@info", "No results")
    }

    KSvg.FrameSvgItem {
        id: popup
        visible: false
        imagePath: "dialogs/background"
    }

    // Account and power, up to the edges of the popup.
    Rectangle {
        id: footer
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            leftMargin: -popup.margins.left + 1
            rightMargin: -popup.margins.right + 1
            bottomMargin: -popup.margins.bottom + 1
        }
        height: 60 + popup.margins.bottom
        color: Qt.alpha(Kirigami.Theme.textColor, 0.04)
        bottomLeftRadius: 7
        bottomRightRadius: 7

        Rectangle {
            width: parent.width
            height: 1
            color: Qt.alpha(Kirigami.Theme.textColor, 0.08)
        }
        FooterButton {
            id: account
            anchors {
                left: parent.left
                leftMargin: root.sideMargin - 8
                verticalCenter: parent.verticalCenter
            }
            text: user.fullName || user.loginName
            onClicked: accountMenu.openRelative()
            contentItem: RowLayout {
                spacing: 10
                KirigamiComponents.Avatar {
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    source: user.faceIconUrl
                    name: account.text
                }
                PlasmaComponents.Label {
                    text: account.text
                    textFormat: Text.PlainText
                }
            }

            PlasmaExtras.Menu {
                id: accountMenu
                visualParent: account
                placement: PlasmaExtras.Menu.TopPosedLeftAlignedPopup
                PlasmaExtras.MenuItem {
                    text: i18nc("@action:inmenu", "Change account settings")
                    icon: "user-identity"
                    onClicked: {
                        Qt.openUrlExternally("systemsettings://kcm_users");
                        root.menu.expanded = false;
                    }
                }
                PlasmaExtras.MenuItem {
                    text: i18nc("@action:inmenu", "Lock")
                    icon: "system-lock-screen"
                    visible: session.canLock
                    onClicked: session.lock()
                }
                PlasmaExtras.MenuItem {
                    text: i18nc("@action:inmenu", "Switch user")
                    icon: "system-switch-user"
                    visible: session.canSwitchUser
                    onClicked: session.switchUser()
                }
                PlasmaExtras.MenuItem {
                    text: i18nc("@action:inmenu", "Sign out")
                    icon: "system-log-out"
                    visible: session.canLogout
                    onClicked: session.requestLogout()
                }
            }
        }
        FooterButton {
            id: power
            anchors {
                right: parent.right
                rightMargin: root.sideMargin - 8
                verticalCenter: parent.verticalCenter
            }
            text: i18nc("@action:button", "Power")
            onClicked: powerMenu.openRelative()
            contentItem: Kirigami.Icon {
                implicitWidth: 20
                implicitHeight: 20
                roundToIconSize: false
                source: "system-shutdown-symbolic"
            }

            PlasmaExtras.Menu {
                id: powerMenu
                visualParent: power
                placement: PlasmaExtras.Menu.TopPosedRightAlignedPopup
                PlasmaExtras.MenuItem {
                    text: i18nc("@action:inmenu", "Sleep")
                    icon: "system-suspend"
                    visible: session.canSuspend
                    onClicked: session.suspend()
                }
                PlasmaExtras.MenuItem {
                    text: i18nc("@action:inmenu", "Hibernate")
                    icon: "system-suspend-hibernate"
                    visible: session.canHibernate
                    onClicked: session.hibernate()
                }
                PlasmaExtras.MenuItem {
                    text: i18nc("@action:inmenu", "Shut down")
                    icon: "system-shutdown"
                    visible: session.canShutdown
                    onClicked: session.requestShutdown()
                }
                PlasmaExtras.MenuItem {
                    text: i18nc("@action:inmenu", "Restart")
                    icon: "system-reboot"
                    visible: session.canReboot
                    onClicked: session.requestReboot()
                }
            }
        }
    }
}
