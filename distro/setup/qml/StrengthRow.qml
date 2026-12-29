import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import org.kde.kirigami as Kirigami

/** One of the things that protect the computer, and whether it is already working. */
Item {
    id: row

    property string text
    property string icon
    property bool ready: false
    /** It is the one that is being told about. */
    property bool now: false
    /** Nothing more is going to be done: what is not ready stays that way. */
    property bool over: false

    implicitHeight: 38
    Accessible.role: Accessible.ListItem
    Accessible.name: ready ? i18nc("@info:status", "%1: working", text)
        : over ? i18nc("@info:status", "%1: left for later", text)
        : i18nc("@info:status", "%1: being turned on", text)

    onVisibleChanged: {
        if (visible) {
            entering.restart();
        }
    }
    Component.onCompleted: {
        if (visible) {
            entering.restart();
        }
    }

    ParallelAnimation {
        id: entering
        NumberAnimation { target: content; property: "opacity"; from: 0; to: 1; duration: Look.slide * 1.4 }
        NumberAnimation { target: shift; property: "x"; from: 28; to: 0; duration: Look.slide * 1.8; easing.type: Easing.OutCubic }
    }

    Item {
        id: content
        anchors.fill: parent
        transform: Translate { id: shift }

        Rectangle {
            anchors.fill: parent
            radius: Look.radius
            color: Qt.alpha(Look.accent, Look.dark ? 0.24 : 0.1)
            opacity: row.now ? 1 : 0
            Behavior on opacity {
                NumberAnimation { duration: Look.slide }
            }
        }
        RowLayout {
            anchors { fill: parent; leftMargin: 12; rightMargin: 12 }
            spacing: 14

            Kirigami.Icon {
                implicitWidth: 22
                implicitHeight: 22
                source: row.icon
            }
            Words {
                Layout.fillWidth: true
                text: row.text
                strong: row.now
                wrapMode: Text.NoWrap
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Words {
                visible: row.over && !row.ready
                text: i18nc("@info:status", "For later")
                small: true
                dim: true
                Accessible.ignored: true
            }
            Item {
                visible: row.ready || !row.over
                implicitWidth: 22
                implicitHeight: 22

                // That of the theme is a gear wheel, and here there are several together.
                Shape {
                    id: ring
                    anchors.centerIn: parent
                    width: 20
                    height: 20
                    visible: !row.ready && !row.over
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        fillColor: "transparent"
                        strokeColor: Look.accent
                        strokeWidth: 2.5
                        capStyle: ShapePath.RoundCap
                        PathAngleArc { centerX: 10; centerY: 10; radiusX: 8; radiusY: 8; startAngle: 0; sweepAngle: 250 }
                    }
                    RotationAnimator on rotation {
                        from: 0
                        to: 360
                        duration: 1100
                        loops: Animation.Infinite
                        running: ring.visible
                    }
                }
                Rectangle {
                    id: tick
                    anchors.centerIn: parent
                    width: 20
                    height: 20
                    radius: 10
                    color: Look.good
                    scale: row.ready ? 1 : 0
                    visible: scale > 0
                    Behavior on scale {
                        NumberAnimation { duration: Look.slide * 1.4; easing.type: Easing.OutBack }
                    }
                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: 16
                        height: 16
                        source: "checkmark-symbolic"
                        isMask: true
                        color: Look.dark ? "#1b1b1b" : "white"
                    }
                }
            }
        }
    }
}
