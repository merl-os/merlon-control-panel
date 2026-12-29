import QtQuick
import org.kde.kirigami as Kirigami

/** A picture cut as a circle. */
Kirigami.ShadowedImage {
    radius: width / 2
    sourceSize: Qt.size(256, 256)
    fillMode: Image.PreserveAspectCrop
    color: "transparent"
}
