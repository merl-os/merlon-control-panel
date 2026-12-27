import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.private.volume as Volume

/** Where the sound comes out and which microphone is in use, with its gain. */
ColumnLayout {
    id: root

    readonly property var source: Volume.PreferredDevice.source
    /** What PulseAudio calls 100 %. */
    readonly property int fullVolume: 65536
    readonly property int gain: source ? Math.round(source.volume / fullVolume * 100) : 0
    /** With several of each, more than the other pages. */
    readonly property int wantedHeight: heading.height + lists.implicitHeight + footer.implicitHeight + 2 * spacing

    signal closed
    signal settingsRequested

    function setGain(percent: int): void {
        source.muted = percent === 0;
        source.volume = Math.round(percent / 100 * fullVolume);
    }
    function toggleMicrophone(): void {
        source.muted = !source.muted;
    }
    /** With so many that they do not fit, the output in use may be further down. */
    function showCurrent(): void {
        for (let i = 0; i < sinks.count; ++i) {
            const row = sinks.itemAt(i);
            if (row?.current) {
                scroll.contentItem.contentY = Math.max(0, row.y + row.height - scroll.height);
            }
        }
    }

    spacing: 4

    component Title: PlasmaComponents.Label {
        Layout.fillWidth: true
        Layout.leftMargin: 10
        Layout.topMargin: 4
        textFormat: Text.PlainText
        font: Kirigami.Theme.smallFont
        opacity: 0.75
        Accessible.role: Accessible.Heading
    }
    /** Without those that have nothing plugged in, unless it is the one in use. */
    component Plugged: Volume.PulseObjectFilterModel {
        filters: [{
            role: "PulseObject",
            value: device => device.default || device.ports.length === 0 || device.ports.some(port => port.availability !== Volume.Port.Unavailable)
        }]
    }

    RowLayout {
        id: heading
        Layout.fillWidth: true
        Layout.preferredHeight: 36
        spacing: 4

        FlatButton {
            icon.name: "go-previous-symbolic"
            text: i18nc("@action:button", "Back")
            onClicked: root.closed()
        }
        PlasmaComponents.Label {
            Layout.fillWidth: true
            text: i18nc("@title", "Sound")
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
        }
    }
    PlasmaComponents.ScrollView {
        id: scroll
        Layout.fillWidth: true
        Layout.fillHeight: true
        contentWidth: availableWidth
        // It only changes while the page opens, not when somebody is moving the list.
        onHeightChanged: Qt.callLater(root.showCurrent)
        PlasmaComponents.ScrollBar.horizontal.policy: PlasmaComponents.ScrollBar.AlwaysOff

        ColumnLayout {
            id: lists
            width: scroll.availableWidth
            spacing: 2

            Title {
                visible: sinks.count > 0
                text: i18nc("@title:group where the sound comes out", "Output")
            }
            Repeater {
                id: sinks
                model: Plugged {
                    sourceModel: Volume.SinkModel {}
                }
                AudioRow {
                    Layout.fillWidth: true
                    fallbackIcon: "audio-speakers-symbolic"
                }
            }
            Title {
                Layout.topMargin: 12
                visible: sources.count > 0
                text: i18nc("@title:group microphones", "Input")
            }
            Repeater {
                id: sources
                model: Plugged {
                    sourceModel: Volume.SourceModel {}
                }
                AudioRow {
                    Layout.fillWidth: true
                    fallbackIcon: "audio-input-microphone-symbolic"
                }
            }
            PlasmaComponents.Label {
                Layout.fillWidth: true
                Layout.margins: 10
                visible: sources.count === 0
                text: i18nc("@info", "There is no microphone connected")
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                opacity: 0.7
            }
        }
    }
    ColumnLayout {
        id: footer
        Layout.fillWidth: true
        spacing: 4

        // Out of the list, so that it is always in sight.
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            visible: gainSlider.visible

            PlasmaComponents.Label {
                Layout.fillWidth: true
                text: i18nc("@label:slider", "Microphone gain")
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                opacity: 0.75
            }
            PlasmaComponents.Label {
                text: root.source?.muted ? i18nc("@info:status microphone", "Muted") : i18nc("@info level of the microphone", "%1%", root.gain)
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                opacity: 0.75
            }
        }
        SliderRow {
            id: gainSlider
            Layout.fillWidth: true
            Layout.leftMargin: 4
            visible: sources.count > 0 && root.source !== null && root.source !== undefined
            name: i18nc("@label:slider", "Microphone gain")
            icon.name: Volume.AudioIcon.forVolume(root.gain, root.source?.muted ?? false, "microphone-sensitivity") + "-symbolic"
            iconText: root.source?.muted ? i18nc("@action:button", "Unmute the microphone") : i18nc("@action:button", "Mute the microphone")
            to: 100
            value: root.gain
            onMoved: value => root.setGain(value)
            onIconClicked: root.toggleMicrophone()
        }
        // What it hears, to know how much gain is enough. It only listens while it is in sight.
        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 50
            Layout.rightMargin: 14
            Layout.bottomMargin: 8
            implicitHeight: 4
            radius: 2
            visible: gainSlider.visible
            color: Qt.alpha(Kirigami.Theme.textColor, 0.12)
            Accessible.ignored: true

            Rectangle {
                width: parent.width * Math.min(1, meter.available ? meter.volume : 0)
                height: parent.height
                radius: 2
                color: Kirigami.Theme.positiveTextColor

                Behavior on width {
                    NumberAnimation {
                        duration: Kirigami.Units.shortDuration
                    }
                }
            }
            Volume.VolumeMonitor {
                id: meter
                target: gainSlider.visible && !root.source.muted ? root.source : null
            }
        }
        TextButton {
            Layout.fillWidth: true
            text: i18nc("@action:button", "More sound settings")
            onClicked: root.settingsRequested()
        }
    }
}
