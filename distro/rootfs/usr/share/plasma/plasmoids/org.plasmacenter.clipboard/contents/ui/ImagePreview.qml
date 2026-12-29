import QtQuick
import org.kde.kquickcontrolsaddons as Addons

/** The image that is copied, whole and never larger than it is. */
Item {
    id: root

    property var source
    readonly property string summary: i18nc("@info width and height in pixels", "Image of %1 × %2", image.nativeWidth, image.nativeHeight)
    readonly property real shrink: Math.min(1, width / Math.max(1, image.nativeWidth), 200 / Math.max(1, image.nativeHeight))

    implicitHeight: Math.round(image.nativeHeight * shrink)

    Addons.QImageItem {
        id: image
        anchors.centerIn: parent
        width: Math.round(nativeWidth * root.shrink)
        height: root.implicitHeight
        fillMode: Addons.QImageItem.PreserveAspectFit
        smooth: true
        image: root.source
    }
}
