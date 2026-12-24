import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

/** A setting with a few values to pick from. */
SettingRow {
    id: root

    /** [{ value, text }] */
    required property var choices
    required property var value

    signal picked(value: var)

    QQC2.ComboBox {
        id: box
        objectName: "choices"
        Layout.preferredWidth: 180
        model: root.choices
        textRole: "text"
        valueRole: "value"
        Accessible.name: root.text
        onActivated: root.picked(currentValue)

        // Not a binding: the control breaks it when it is used.
        function show(): void {
            currentIndex = root.choices.findIndex(choice => choice.value === root.value);
        }
        Component.onCompleted: show()
        Connections {
            target: root
            function onValueChanged(): void {
                box.show();
            }
        }
    }
}
