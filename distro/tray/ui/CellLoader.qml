import QtQuick

/** The icon that each kind of entry of the model needs. */
Loader {
    id: root

    required property int index
    required property var model
    property bool onTaskbar: false

    readonly property url wanted: {
        switch (model.itemType) {
        case "Plasmoid":
            return model.hasApplet ? Qt.resolvedUrl("AppletCell.qml") : "";
        case "StatusNotifier":
            return Qt.resolvedUrl("ApplicationCell.qml");
        case "BackgroundApp":
            return Qt.resolvedUrl("BackgroundCell.qml");
        }
        return "";
    }
    // With its properties from the start: they are required ones.
    onWantedChanged: setSource(wanted, {
        index: Qt.binding(() => index),
        model: Qt.binding(() => model),
        status: Qt.binding(() => model.status),
        onTaskbar: onTaskbar
    })
}
