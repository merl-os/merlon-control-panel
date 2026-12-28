import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/** What all the pages have: a question, why it is asked, and its answers under it. */
FocusScope {
    id: page

    property string title
    property string detail
    /** The drawing beside it, in art/. */
    property string art
    /** Whether it can go on. */
    property bool ready: true
    /** There is something that can be left without an answer. */
    property string nextText: i18nc("@action:button", "Next")
    default property alias content: column.data
    property alias spacing: column.spacing

    /** Go on, as if the button had been pressed. */
    signal next()

    /** Each time that it comes into sight. */
    function shown(): void {}

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        Words {
            Layout.fillWidth: true
            text: page.title
            strong: true
            font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.9
            Accessible.role: Accessible.Heading
        }
        Words {
            Layout.fillWidth: true
            visible: text.length > 0
            text: page.detail
            dim: true
        }
        ColumnLayout {
            id: column
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 14
            spacing: 10
        }
    }
}
