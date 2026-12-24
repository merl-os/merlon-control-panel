import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.plasmacenter.tray

/** What is not on the taskbar, with its name: first the applications, then what is of Plasma. */
PlasmaComponents.ScrollView {
    id: root

    required property TrayFilter applications
    required property TrayFilter ofSystem

    readonly property int columns: 4
    readonly property int cellWidth: 92
    readonly property int cellHeight: 82

    implicitWidth: columns * cellWidth
    contentWidth: availableWidth
    // The columns always fit, but it showed up when a group appeared later than the popup.
    QQC2.ScrollBar.horizontal.policy: QQC2.ScrollBar.AlwaysOff
    background: null

    component Section: ColumnLayout {
        id: section

        property alias title: title.text
        property alias model: grid.model

        Layout.fillWidth: true
        spacing: 2
        visible: grid.count > 0

        PlasmaComponents.Label {
            id: title
            Layout.leftMargin: 8
            textFormat: Text.PlainText
            font: Kirigami.Theme.smallFont
            opacity: 0.75
            Accessible.role: Accessible.Heading
        }
        GridView {
            id: grid
            Layout.fillWidth: true
            implicitHeight: Math.ceil(count / root.columns) * cellHeight
            cellWidth: Math.floor(width / root.columns)
            cellHeight: root.cellHeight
            interactive: false
            delegate: CellLoader {
                width: grid.cellWidth
                height: grid.cellHeight
            }
        }
    }

    ColumnLayout {
        width: root.availableWidth
        spacing: 12

        Section {
            title: i18nc("@title:group icons of the taskbar", "Applications")
            model: root.applications
        }
        Section {
            title: i18nc("@title:group icons of the taskbar", "System")
            model: root.ofSystem
        }
    }
}
