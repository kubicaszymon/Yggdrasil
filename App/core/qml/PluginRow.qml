import QtQuick
import QtQuick.Shapes

// A branch of the tree with the name of a plugin
Item {
    id: row

    required property int index
    required property string name
    required property string error
    readonly property bool broken: error !== ""
    property bool grown: false

    // Visible part of the branch, from 0 to 1
    property real branchLength: grown ? 1 : 0

    opacity: grown ? 1 : 0

    Behavior on branchLength {
        GrowAnimation {
            duration: 450
        }
    }

    Behavior on opacity {
        NumberAnimation {
            duration: 250
        }
    }

    Shape {
        id: branch

        width: 58
        height: parent.height
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: 5
            strokeColor: row.broken ? Theme.warning : Theme.branch
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            trim.end: row.branchLength

            PathSvg {
                path: "M4 45C6 30 16 24 30 24C47 24 50 7 38 7C29 7 29 18 37 17"
            }
        }
    }

    Column {
        anchors.left: branch.right
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4

        Text {
            width: parent.width
            text: row.name
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 18
            font.bold: true
        }

        Text {
            visible: row.broken
            width: parent.width
            text: row.error
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.warning
            font.pixelSize: 15
        }
    }
}
