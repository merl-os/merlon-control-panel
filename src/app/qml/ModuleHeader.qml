import QtQuick
import org.kde.kirigami as Kirigami

Rectangle {
    implicitWidth: 600
    implicitHeight: title.implicitHeight + 40

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Window
    color: Kirigami.Theme.backgroundColor

    PageTitle {
        id: title
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.verticalCenter: parent.verticalCenter
    }
}
