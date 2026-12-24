pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

// The tree. Every plugin is a branch, the first one is the lowest.
Flickable {
    id: tree

    required property list<Plugin> plugins
    // Shown when there are no plugins
    required property string emptyTitle
    required property string emptyText
    property bool startAllowed: true
    // The plugin from the question "Stop ...?", there is only one at a time
    property Plugin asked: null

    readonly property int found: plugins.length
    // Branches grow one after another, this is how many are there now
    property int branches: 0
    readonly property int branchHeight: 46
    property real trunkHeight: branches > 0 ? branches * branchHeight - 16 : 34

    signal settingsClicked(plugin: Plugin)

    implicitHeight: {
        if (found === 0)
            return empty.height + 41;
        return branches > 0 ? branches * branchHeight + 20 : 66;
    }
    // The tree stands on the bottom also when there is more place
    contentHeight: Math.max(implicitHeight, height)
    // With too many plugins for the screen the lowest ones are shown first
    contentY: contentHeight - height
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    onVisibleChanged: asked = null

    ScrollBar.vertical: ScrollBar {}

    Behavior on trunkHeight {
        GrowAnimation {}
    }

    // The question disappears when the plugin ends by itself
    Connections {
        target: tree.asked

        function onStatusChanged(): void {
            if (!tree.asked.canStop)
                tree.asked = null;
        }
    }

    Timer {
        running: tree.visible && tree.branches < tree.found
        repeat: true
        // The first branch waits until the window is open
        interval: tree.branches === 0 ? 550 : 250
        onTriggered: tree.branches += 1
    }

    Shape {
        x: 10
        y: tree.contentHeight - height
        width: 60
        height: 34
        preferredRendererType: Shape.CurveRenderer

        // Trunk
        ShapePath {
            strokeWidth: -1
            fillColor: Theme.tree
            startX: 22
            startY: 34

            PathLine {
                x: 25.5
                y: 34 - tree.trunkHeight
            }

            PathLine {
                x: 30.5
                y: 34 - tree.trunkHeight
            }

            PathLine {
                x: 34
                y: 34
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

    Repeater {
        model: tree.plugins

        PluginRow {
            required property int index
            required property Plugin modelData

            plugin: modelData
            x: 34
            y: tree.contentHeight - (index + 1) * tree.branchHeight - 14
            width: tree.width - x - 12
            height: tree.branchHeight
            grown: index < tree.branches
            startAllowed: tree.startAllowed
            asking: tree.asked === plugin
            onSettingsClicked: tree.settingsClicked(plugin)
            onStopClicked: tree.asked = plugin
            onCancelClicked: tree.asked = null
        }
    }

    Column {
        id: empty

        visible: tree.found === 0
        x: 82
        y: tree.contentHeight - height - 22
        width: tree.width - x - 20

        Text {
            width: parent.width
            text: tree.emptyTitle
            wrapMode: Text.Wrap
            lineHeight: 1.35
            color: Theme.text
        }

        Text {
            width: parent.width
            text: tree.emptyText
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            lineHeight: 1.35
            color: Theme.softText
        }
    }
}
