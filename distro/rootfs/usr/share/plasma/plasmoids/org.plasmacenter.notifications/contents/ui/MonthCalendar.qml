import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/** The current month, and the others with the wheel or the arrows. It can be folded to one line. */
ColumnLayout {
    id: root

    required property date today
    /** Goes back to today when it is no longer on screen. */
    property bool active: true
    property bool folded: false

    /** Months from the current one. */
    property int offset: 0
    readonly property date month: new Date(today.getFullYear(), today.getMonth() + offset, 1)
    readonly property int firstDay: Qt.locale().firstDayOfWeek
    /** The one at the top left, which may be of the month before. */
    readonly property date start: new Date(month.getFullYear(), month.getMonth(), 1 - (month.getDay() - firstDay + 7) % 7)

    spacing: 4
    onActiveChanged: offset = 0

    function capitalized(text: string): string {
        return text.charAt(0).toLocaleUpperCase() + text.slice(1);
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 8
        Layout.preferredHeight: 40

        PlasmaComponents.Label {
            Layout.fillWidth: true
            text: root.capitalized(root.today.toLocaleDateString(Qt.locale(), Locale.LongFormat))
            textFormat: Text.PlainText
            elide: Text.ElideRight
        }
        FlatButton {
            icon.name: root.folded ? "arrow-up-symbolic" : "arrow-down-symbolic"
            text: root.folded ? i18nc("@action:button", "Show the calendar") : i18nc("@action:button", "Hide the calendar")
            onClicked: root.folded = !root.folded
        }
    }
    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 8
        visible: !root.folded

        PlasmaComponents.Label {
            Layout.fillWidth: true
            // As text: a number would get the thousands separator, “2,026”.
            text: root.capitalized(i18nc("@title month and year", "%1 %2", Qt.locale().standaloneMonthName(root.month.getMonth()), String(root.month.getFullYear())))
            textFormat: Text.PlainText
            font.weight: Font.DemiBold

            TapHandler {
                onTapped: root.offset = 0
            }
        }
        FlatButton {
            icon.name: "arrow-up-symbolic"
            text: i18nc("@action:button", "Previous month")
            onClicked: --root.offset
        }
        FlatButton {
            icon.name: "arrow-down-symbolic"
            text: i18nc("@action:button", "Next month")
            onClicked: ++root.offset
        }
    }
    GridLayout {
        Layout.fillWidth: true
        visible: !root.folded
        columns: 7
        columnSpacing: 0
        rowSpacing: 0
        uniformCellWidths: true

        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: event => {
                rotated += event.angleDelta.y;
                // A whole step of the wheel, that touchpads give little by little.
                if (Math.abs(rotated) >= 120) {
                    root.offset -= Math.sign(rotated);
                    rotated = 0;
                }
            }
            property real rotated: 0
        }

        Repeater {
            model: 7

            PlasmaComponents.Label {
                required property int index

                Layout.fillWidth: true
                Layout.preferredHeight: 32
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: root.capitalized(Qt.locale().standaloneDayName((root.firstDay + index) % 7, Locale.ShortFormat)).slice(0, 2)
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
            }
        }
        Repeater {
            model: 42

            Item {
                id: cell

                required property int index
                readonly property date day: new Date(root.start.getFullYear(), root.start.getMonth(), root.start.getDate() + index)
                readonly property bool isToday: day.toDateString() === root.today.toDateString()

                Layout.fillWidth: true
                Layout.preferredHeight: 36

                Rectangle {
                    anchors.centerIn: parent
                    width: 32
                    height: 32
                    radius: 16
                    color: cell.isToday ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, over.hovered ? 0.08 : 0)
                }
                HoverHandler {
                    id: over
                }
                PlasmaComponents.Label {
                    anchors.centerIn: parent
                    text: cell.day.getDate()
                    textFormat: Text.PlainText
                    color: cell.isToday ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
                    opacity: cell.isToday || cell.day.getMonth() === root.month.getMonth() ? 1 : 0.5
                }
            }
        }
    }
}
