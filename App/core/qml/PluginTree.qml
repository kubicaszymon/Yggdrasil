import QtQuick
import QtQuick.Shapes

// The tree. Plugins will be its branches, for now it is only a short trunk.
Item {
    implicitHeight: 66

    Shape {
        x: 10
        anchors.bottom: parent.bottom
        width: 60
        height: 34
        preferredRendererType: Shape.CurveRenderer

        // Trunk
        ShapePath {
            strokeWidth: -1
            fillColor: Theme.tree

            PathSvg {
                path: "M22 34L25.5 0H30.5L34 34Z"
            }
        }

        // Roots
        ShapePath {
            strokeWidth: -1
            fillColor: Theme.tree

            PathSvg {
                path: "M4 34C18 30 25 19 26 0H30C31 19 38 30 52 34Z"
            }
        }
    }
}
