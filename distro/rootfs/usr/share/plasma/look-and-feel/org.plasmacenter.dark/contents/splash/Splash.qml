import QtQuick
import QtQuick.Shapes

/** While the session starts: the wallpaper and a ring that turns. */
Rectangle {
    id: root

    /** Set by KSplash as the session advances; it closes this by itself after the last one. */
    property int stage

    color: "#0b2447"

    Image {
        anchors.fill: parent
        source: "../../../../../wallpapers/PlasmaCenter/contents/images_dark/3840x2160.jpg"
        sourceSize: Qt.size(root.width, root.height)
        fillMode: Image.PreserveAspectCrop
    }

    Shape {
        id: ring
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height * 0.72
        width: 48
        height: 48
        preferredRendererType: Shape.CurveRenderer
        opacity: root.stage >= 6 ? 0 : 1

        Behavior on opacity {
            NumberAnimation {
                duration: 200
            }
        }

        ShapePath {
            fillColor: "transparent"
            strokeColor: "#ffffff"
            strokeWidth: 4
            capStyle: ShapePath.RoundCap

            PathAngleArc {
                id: arc
                centerX: 24
                centerY: 24
                radiusX: 20
                radiusY: 20
                sweepAngle: 40
            }
        }
        NumberAnimation on rotation {
            from: 0
            to: 360
            duration: 1100
            loops: Animation.Infinite
        }
        SequentialAnimation {
            running: true
            loops: Animation.Infinite
            NumberAnimation {
                target: arc
                property: "sweepAngle"
                to: 250
                duration: 900
                easing.type: Easing.InOutSine
            }
            NumberAnimation {
                target: arc
                property: "sweepAngle"
                to: 40
                duration: 900
                easing.type: Easing.InOutSine
            }
        }
    }
}
