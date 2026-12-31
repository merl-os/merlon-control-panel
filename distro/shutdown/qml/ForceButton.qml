import QtQuick

/** Loses what is not saved, so it has to be pressed twice. */
PlainButton {
    id: root

    property string question: i18nc("@action:button second press, to confirm", "Lose what is not saved")
    required property string offer
    property bool sure: false

    signal confirmed()

    text: sure ? question : offer
    danger: sure
    onClicked: {
        if (sure) {
            confirmed();
        }
        sure = !sure;
    }
    onActiveFocusChanged: {
        if (!activeFocus) {
            sure = false;
        }
    }

    Timer {
        running: root.sure
        interval: 6000
        onTriggered: root.sure = false
    }
}
