import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** The whole screen: the wallpaper out of focus and, in front, a card with the page of now. */
QQC2.ApplicationWindow {
    id: main

    property bool windowed: false
    property string firstPage
    /** In the order that they are asked. The names are those of --page. */
    readonly property var pages: [
        {name: "language", file: "LanguagePage.qml"},
        {name: "region", file: "RegionPage.qml"},
        {name: "keyboard", file: "KeyboardPage.qml"},
        {name: "network", file: "NetworkPage.qml"},
        {name: "computer", file: "ComputerPage.qml"},
        {name: "account", file: "AccountPage.qml"},
        {name: "avatar", file: "AvatarPage.qml"},
        {name: "look", file: "LookPage.qml"},
    ].concat(Setup.protects ? [{name: "protection", file: "ProtectionPage.qml"}] : [])
    property int index: 0
    /** Each page tells when it comes into sight. */
    property var page: null
    readonly property bool last: index === pages.length - 1
    readonly property bool ending: Setup.state.length > 0

    function go(to: int): void {
        if (to < 0 || to >= pages.length || to === index) {
            return;
        }
        index = to;
    }
    function forward(): void {
        if (ending || !page?.ready) {
            return;
        }
        last ? Setup.apply() : go(index + 1);
    }

    title: i18nc("@title:window", "Welcome to MerlOS")
    width: 1366
    height: 768
    visibility: windowed ? Window.Windowed : Window.FullScreen
    visible: true
    color: Look.dark ? "#10131c" : "#dfe8f7"
    onActiveChanged: {
        if (active && !activeFocusItem) {
            page?.shown();
        }
    }
    // Without an account there is nothing behind: it only ends with one of its buttons.
    onClosing: close => close.accepted = windowed

    Component.onCompleted: {
        const asked = pages.findIndex(one => one.name === firstPage);
        if (asked > 0) {
            index = asked;
        }
    }

    Binding { target: Look; property: "text"; value: Kirigami.Theme.textColor }
    Binding { target: Look; property: "window"; value: Kirigami.Theme.backgroundColor }
    Binding { target: Look; property: "accent"; value: Setup.accent || Kirigami.Theme.focusColor }
    Binding { target: Look; property: "bad"; value: Kirigami.Theme.negativeTextColor }
    Binding { target: Look; property: "good"; value: Kirigami.Theme.positiveTextColor }

    // Read so small that enlarging it leaves it out of focus, without any effect to calculate.
    Image {
        id: backdrop
        readonly property var picture: Setup.wallpapers.find(one => one.id === Setup.wallpaper) ?? Setup.wallpapers[0]
        anchors.fill: parent
        source: picture ? "image://backdrop/" + encodeURIComponent(Look.dark ? picture.dark : picture.light) : ""
        fillMode: Image.PreserveAspectCrop
        smooth: true
    }

    Kirigami.ShadowedRectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(1120, parent.width - 48)
        height: Math.min(700, parent.height - 72)
        radius: 12
        color: Look.card
        border.width: 1
        border.color: Look.line
        shadow.size: 48
        shadow.yOffset: 14
        shadow.color: Qt.rgba(0, 0, 0, Look.dark ? 0.5 : 0.2)

        RowLayout {
            anchors.fill: parent
            visible: !main.ending
            spacing: 0

            // The drawing.
            Item {
                Layout.fillHeight: true
                Layout.preferredWidth: Math.round(card.width * 0.4)

                Image {
                    id: art
                    anchors.centerIn: parent
                    width: Math.min(parent.width - 40, parent.height - 160, 400)
                    height: width
                    visible: main.page?.art.length > 0
                    source: main.page?.art ? "../art/" + main.page.art + ".png" : ""
                    sourceSize: Qt.size(800, 800)
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                    onSourceChanged: appear.restart()
                }
                // In the page of the pictures, the one chosen takes its place.
                Column {
                    anchors.centerIn: parent
                    visible: !art.visible
                    spacing: 18
                    Portrait {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 240
                        height: 240
                        source: Setup.avatar
                    }
                    Words {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: Setup.fullName
                        strong: true
                        font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.5
                    }
                }
                ParallelAnimation {
                    id: appear
                    NumberAnimation { target: art; property: "opacity"; from: 0; to: 1; duration: Look.slide }
                    NumberAnimation { target: art; property: "scale"; from: 0.94; to: 1; duration: Look.slide * 1.6; easing.type: Easing.OutCubic }
                }
                QQC2.ToolButton {
                    id: back
                    objectName: "back"
                    anchors { left: parent.left; top: parent.top; margins: 16 }
                    width: 38
                    height: 38
                    visible: main.index > 0
                    // The Tab key reaches it after the page and its button.
                    icon.name: LayoutMirroring.enabled ? "go-next-symbolic" : "go-previous-symbolic"
                    Accessible.name: i18nc("@action:button", "Back")
                    QQC2.ToolTip.text: Accessible.name
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: 700
                    onClicked: main.go(main.index - 1)
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: 44
                Layout.rightMargin: 44
                Layout.bottomMargin: 28
                spacing: 20

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: moving.running

                    Repeater {
                        id: repeater
                        model: main.pages

                        Loader {
                            required property var modelData
                            required property int index
                            readonly property bool now: index === main.index
                            property bool seen: now

                            function show(): void {
                                if (now && item) {
                                    main.page = item;
                                    item.shown();
                                }
                            }
                            onNowChanged: {
                                seen = true;
                                show();
                            }
                            onLoaded: show()
                            objectName: modelData.name
                            width: parent.width
                            height: parent.height
                            active: seen
                            asynchronous: false
                            visible: now
                            enabled: now
                            focus: now
                            source: modelData.file

                            Connections {
                                target: item
                                function onNext(): void {
                                    main.forward();
                                }
                            }
                        }
                    }
                    transform: Translate { id: place }
                    ParallelAnimation {
                        id: moving
                        NumberAnimation { target: place; property: "x"; from: 36; to: 0; duration: Look.slide * 1.4; easing.type: Easing.OutCubic }
                        NumberAnimation { target: repeater.parent; property: "opacity"; from: 0; to: 1; duration: Look.slide }
                    }
                    Connections {
                        target: main
                        function onIndexChanged(): void {
                            moving.restart();
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Repeater {
                        model: main.pages.length
                        Rectangle {
                            required property int index
                            implicitWidth: index === main.index ? 18 : 6
                            implicitHeight: 6
                            radius: 3
                            color: index === main.index ? Look.accent : Qt.alpha(Look.text, index < main.index ? 0.45 : 0.18)
                            Behavior on implicitWidth {
                                NumberAnimation { duration: Look.slide; easing.type: Easing.OutCubic }
                            }
                        }
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    FontMetrics {
                        id: metrics
                        font: Kirigami.Theme.defaultFont
                    }
                    QQC2.Button {
                        objectName: "next"
                        implicitWidth: Math.max(132, Math.ceil(metrics.advanceWidth(text)) + 48)
                        implicitHeight: 36
                        highlighted: true
                        enabled: main.page?.ready ?? false
                        text: main.last ? i18nc("@action:button", "Create my account") : main.page?.nextText ?? ""
                        onClicked: main.forward()
                        Keys.onReturnPressed: clicked()
                        Keys.onEnterPressed: clicked()
                    }
                }
            }
        }
        Loader {
            anchors.fill: parent
            active: main.ending
            visible: active
            source: "EndPage.qml"
        }
    }

    Row {
        anchors { right: parent.right; bottom: parent.bottom; margins: 10 }
        visible: !main.ending
        spacing: 4

        QQC2.ToolButton {
            id: other
            objectName: "other"
            width: 40
            height: 40
            icon.name: "system-shutdown-symbolic"
            Accessible.name: i18nc("@action:button", "Shut down and other options")
            onClicked: menu.popup(other, 0, -menu.height - 4)

            QQC2.Menu {
                id: menu
                QQC2.MenuItem {
                    text: i18nc("@action:inmenu", "Shut down")
                    icon.name: "system-shutdown-symbolic"
                    onTriggered: Setup.power("poweroff")
                }
                QQC2.MenuItem {
                    text: i18nc("@action:inmenu", "Restart")
                    icon.name: "system-reboot-symbolic"
                    onTriggered: Setup.power("reboot")
                }
                QQC2.MenuSeparator {}
                QQC2.MenuItem {
                    text: i18nc("@action:inmenu", "Use the assistant of KDE")
                    icon.name: "system-switch-user-symbolic"
                    onTriggered: Setup.useClassic()
                }
            }
        }
    }
}
