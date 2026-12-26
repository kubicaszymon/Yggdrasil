pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes
import Yggdrasil.Ui

// Head seen from above, with a nose and ears
Item {
    id: head

    readonly property real radius: width / 2
    // The circle inside, it goes through the outer electrodes
    required property real innerRadius

    component Line: ShapePath {
        strokeWidth: 2
        strokeColor: Theme.border
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin
    }

    component Ear: Shape {
        y: 0.85 * head.radius
        preferredRendererType: Shape.CurveRenderer

        Line {
            // A bigger head has higher ears
            scale: Qt.size(1, 0.3 * head.radius / 50)

            PathSvg {
                path: "M1 5C6 0 12 2 12 10C12 22 10 32 9 40C8 46 5 48 1 46"
            }
        }
    }

    height: width

    Rectangle {
        anchors.centerIn: parent
        width: 2 * head.innerRadius
        height: width
        radius: head.innerRadius
        color: "transparent"
        border.color: Theme.divider
    }

    Rectangle {
        anchors.centerIn: parent
        width: 1.5
        height: parent.height
        color: Theme.divider
    }

    Rectangle {
        anchors.centerIn: parent
        width: parent.width
        height: 1.5
        color: Theme.divider
    }

    // Nose
    Shape {
        x: head.radius - 15
        y: -13
        preferredRendererType: Shape.CurveRenderer

        Line {
            PathSvg {
                path: "M2 15L15 2L28 15"
            }
        }
    }

    Ear {
        x: parent.width - 1
    }

    Ear {
        x: 1
        transform: Scale {
            xScale: -1
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: head.radius
        color: "transparent"
        border.width: 2
        border.color: Theme.border
    }
}
