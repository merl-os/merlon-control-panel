import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/**
 * While everything is being prepared, and how it ended. It takes the whole card.
 *
 * Built-in protections are shown right away as already included, and chosen protections turn ready
 * as soon as the helper streams their completion. The left column cycles through informative cards
 * while work is running without adding any extra wait.
 */
Item {
    id: end

    readonly property bool working: Setup.state === "working"
    readonly property bool failed: Setup.state === "failed"
    readonly property bool done: Setup.state === "done"
    readonly property string firstName: Setup.fullName.trim().split(/\s+/)[0]
    readonly property var steps: ({
        system: i18nc("@info:progress", "Setting the language, the time and the name of the computer…"),
        account: i18nc("@info:progress", "Creating your account…"),
        look: i18nc("@info:progress", "Leaving the desktop to your liking…"),
        protection: i18nc("@info:progress", "Turning on the protections. This can take a few minutes…"),
    })
    readonly property var parts: ({
        system: i18nc("@info", "Part of the language, the time or the name of the computer could not be saved. You can set them in Settings."),
        avatar: i18nc("@info", "Your picture could not be saved. You can choose it again in Settings."),
        look: i18nc("@info", "The look could not be saved. You can choose it again in Settings."),
        protection: i18nc("@info", "Not all the protections could be turned on now. Security will open when you sign in, to finish it."),
    })

    /** Which informative protection card is shown on the left while waiting. */
    property int now: 0
    readonly property var current: strengths.all[now]
    /** Index of the first chosen protection still being turned on, or -1 if none. */
    readonly property int activeTask: strengths.all.findIndex(one => Boolean(one.parts) && !strengths.isReady(one))

    onVisibleChanged: {
        if (visible) {
            focusButton();
        }
    }
    onWorkingChanged: focusButton()

    function focusButton(): void {
        (failed ? back : start).forceActiveFocus();
    }

    Strengths {
        id: strengths
    }
    // Cycles only the informational description on the left while work is in progress; never fakes progress ticks.
    Timer {
        interval: 4000
        repeat: true
        running: end.working && strengths.all.length > 1
        onTriggered: end.now = (end.now + 1) % strengths.all.length
    }

    // If there is no account there is nothing to boast about.
    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(620, parent.width - 80)
        visible: end.failed
        spacing: 10

        Portrait {
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: 22
            implicitWidth: 132
            implicitHeight: 132
            source: Setup.avatar
        }
        Words {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            strong: true
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 2.1
            text: i18nc("@title", "Your account could not be created")
            Accessible.role: Accessible.Heading
        }
        Words {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            dim: true
            text: i18nc("@info", "Nothing has been lost: you can go back, change what is wrong and try again.")
        }
        Words {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            visible: text.length > 0
            small: true
            color: Look.bad
            text: Setup.error
        }
        QQC2.Button {
            id: back
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 14
            implicitWidth: 160
            implicitHeight: 38
            highlighted: true
            text: i18nc("@action:button", "Go back")
            onClicked: Setup.again()
            Keys.onReturnPressed: clicked()
        }
    }

    RowLayout {
        anchors.fill: parent
        visible: !end.failed
        spacing: 0

        // What is being told now.
        Item {
            Layout.fillHeight: true
            Layout.preferredWidth: Math.round(end.width * 0.46)

            ColumnLayout {
                anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 44 }
                spacing: 10

                Item {
                    id: drawing
                    Layout.alignment: Qt.AlignHCenter
                    Layout.bottomMargin: 14
                    implicitWidth: Math.min(300, end.height * 0.46)
                    implicitHeight: implicitWidth

                    // Waves that go out of the shield, as those of a beacon.
                    Repeater {
                        model: 3
                        Rectangle {
                            id: wave
                            required property int index
                            property real phase: 0
                            anchors.centerIn: parent
                            width: drawing.width * (0.6 + 0.6 * phase)
                            height: width
                            radius: width / 2
                            visible: end.working
                            color: Qt.alpha(Look.accent, 0.14 * (1 - phase))
                            border.width: 1
                            border.color: Qt.alpha(Look.accent, 0.35 * (1 - phase))
                            SequentialAnimation {
                                running: end.working
                                PauseAnimation { duration: wave.index * 1200 }
                                NumberAnimation { target: wave; property: "phase"; from: 0; to: 1; duration: 3600; loops: Animation.Infinite }
                            }
                        }
                    }
                    Image {
                        anchors.centerIn: parent
                        width: parent.width * (end.done ? 1 : 0.78)
                        height: width
                        source: end.done ? "../art/ready.png" : "../art/protection.png"
                        sourceSize: Qt.size(600, 600)
                        fillMode: Image.PreserveAspectFit
                        mipmap: true
                    }
                }
                Item {
                    Layout.fillWidth: true
                    // Always that of the longest one, or the drawing would jump.
                    implicitHeight: 124

                    ColumnLayout {
                        id: slogan
                        property var shown: end.current
                        anchors { left: parent.left; right: parent.right; top: parent.top }
                        spacing: 8

                        Words {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            strong: true
                            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.9
                            text: !end.done ? slogan.shown?.headline ?? ""
                                : Setup.skipped.includes("protection") ? i18nc("@title", "Your fortress is almost ready")
                                : i18nc("@title", "Your fortress is ready")
                        }
                        Words {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            dim: true
                            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.1
                            text: end.done ? i18nc("@info", "Sign in with your password and start using MerlOS.") : slogan.shown?.detail ?? ""
                        }
                    }
                    SequentialAnimation {
                        id: changing
                        NumberAnimation { target: slogan; property: "opacity"; to: 0; duration: Look.slide * 0.7 }
                        ScriptAction { script: slogan.shown = Qt.binding(() => end.current) }
                        NumberAnimation { target: slogan; property: "opacity"; to: 1; duration: Look.slide }
                    }
                    Connections {
                        target: end
                        function onNowChanged(): void {
                            if (end.working) {
                                // The words of before stay until they have gone.
                                slogan.shown = slogan.shown;
                                changing.restart();
                            }
                        }
                    }
                }
            }
        }
        // All of them.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 44
            Layout.rightMargin: 44
            Layout.bottomMargin: 28
            spacing: 6

            Words {
                Layout.fillWidth: true
                strong: true
                font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.9
                text: end.done ? i18nc("@title", "All ready, %1", end.firstName) : i18nc("@title", "Getting everything ready, %1", end.firstName)
                Accessible.role: Accessible.Heading
            }
            Words {
                Layout.fillWidth: true
                dim: true
                text: end.done ? i18nc("@info", "This is what protects your computer from the first day.") : end.steps[Setup.step] ?? ""
            }
            Flickable {
                id: flick
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: 14
                contentHeight: list.height
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                // Keep the protection currently being turned on in sight on small screens.
                contentY: end.activeTask >= 0
                    ? Math.max(0, Math.min(contentHeight - height, (end.activeTask + 1) * (rowHeight + list.spacing) - height))
                    : 0
                // Smaller, if that way there is room for all of them.
                readonly property real rowHeight: Math.max(28, Math.min(38, height / strengths.all.length - list.spacing))
                Behavior on contentY {
                    NumberAnimation { duration: Look.slide; easing.type: Easing.OutCubic }
                }

                Column {
                    id: list
                    width: parent.width
                    spacing: 4

                    Repeater {
                        model: strengths.all

                        StrengthRow {
                            required property var modelData
                            required property int index
                            objectName: "strength-" + modelData.id
                            width: list.width
                            height: flick.rowHeight
                            builtIn: !modelData.parts
                            text: modelData.name
                            icon: modelData.icon
                            ready: strengths.isReady(modelData)
                            now: end.working && index === end.activeTask
                            over: end.done
                        }
                    }
                }
            }
            Repeater {
                model: end.done ? Setup.skipped : []
                Words {
                    required property string modelData
                    Layout.fillWidth: true
                    small: true
                    text: end.parts[modelData] ?? modelData
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 10
                Layout.preferredHeight: 38

                QQC2.ProgressBar {
                    Layout.fillWidth: true
                    visible: end.working
                    indeterminate: true
                }
                Item {
                    Layout.fillWidth: true
                    visible: end.done
                }
                QQC2.Button {
                    id: start
                    objectName: "start"
                    implicitWidth: 160
                    implicitHeight: 38
                    visible: end.done
                    highlighted: true
                    text: i18nc("@action:button", "Start")
                    onClicked: Setup.leave()
                    Keys.onReturnPressed: clicked()
                }
            }
        }
    }
}
