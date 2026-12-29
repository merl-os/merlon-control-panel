import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

/** A box to write in, with its name above and what is wrong with it below. */
ColumnLayout {
    id: field

    property string label
    property string hint
    /** What is wrong. It is only said once the person has left the box. */
    property string problem
    property string note
    property alias text: box.text
    property alias box: box
    property bool secret: false
    property bool touched: false
    readonly property bool complains: touched && problem.length > 0
    signal accepted()
    signal edited()

    Layout.fillWidth: true
    spacing: 4

    Words {
        text: field.label
        Accessible.ignored: true
    }
    QQC2.TextField {
        id: box

        property bool revealed: false

        Layout.fillWidth: true
        implicitHeight: 36
        focus: true
        placeholderText: field.hint
        echoMode: field.secret && !revealed ? TextInput.Password : TextInput.Normal
        inputMethodHints: field.secret ? Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase : Qt.ImhNone
        rightPadding: eye.visible ? eye.width + 8 : leftPadding
        Accessible.name: field.label
        Accessible.description: field.complains ? field.problem : field.note
        onTextEdited: field.edited()
        onAccepted: field.accepted()
        onActiveFocusChanged: {
            if (activeFocus) {
                return;
            }
            revealed = false;
            if (text.length > 0) {
                field.touched = true;
            }
        }
        // As in Windows, for whoever does not use the mouse: the button is not in the way of the Tab key.
        Keys.onPressed: event => {
            if (field.secret && event.key === Qt.Key_F8 && event.modifiers & Qt.AltModifier) {
                revealed = !revealed;
                event.accepted = true;
            }
        }

        QQC2.ToolButton {
            id: eye
            objectName: "eye"
            anchors { right: parent.right; rightMargin: 3; verticalCenter: parent.verticalCenter }
            width: 30
            height: 30
            visible: field.secret && box.text.length > 0
            // The Tab key goes from the password to where it is repeated.
            focusPolicy: Qt.NoFocus
            activeFocusOnTab: false
            icon.name: box.revealed ? "password-show-off" : "password-show-on"
            icon.width: 16
            icon.height: 16
            Accessible.name: box.revealed ? i18nc("@action:button", "Hide the password") : i18nc("@action:button", "Show the password")
            onClicked: box.revealed = !box.revealed
        }
    }
    Words {
        Layout.fillWidth: true
        visible: text.length > 0
        small: true
        dim: !field.complains
        color: field.complains ? Look.bad : Look.text
        text: field.complains ? field.problem : field.note
    }
}
