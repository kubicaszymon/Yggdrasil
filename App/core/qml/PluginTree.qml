pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes
import Yggdrasil.Ui

// The tree, which is also a neuron. Every plugin is a branch with a synapse,
// the first one is the lowest.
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
    readonly property int rootsHeight: 74
    // The trunk is the axon. It ends just above the bottom of the highest row.
    property real trunkHeight: Math.max(30, (branches - 1) * branchHeight + 3.5)
    // Half of the width of the trunk at its end, a short trunk is thicker
    readonly property real endWidth: Math.max(2.5, 5.6 - 0.05 * trunkHeight)

    signal settingsClicked(plugin: Plugin)

    implicitHeight: {
        if (found === 0)
            return Math.max(empty.height, rootsHeight) + 34;
        return rootsHeight + (branches > 0 ? branches * branchHeight : 34);
    }
    // The tree stands on the bottom also when there is more place
    contentHeight: Math.max(implicitHeight, height)
    // With too many plugins for the screen the lowest ones are shown first
    contentY: contentHeight - height
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    // Half of the width of the trunk at this height, 0 above its end
    function trunkWidth(height: real): real {
        if (height >= trunkHeight)
            return 0;
        return endWidth + (6.4 - endWidth) * (trunkHeight - height) / (trunkHeight - 12.8);
    }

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

    Repeater {
        model: tree.plugins

        PluginRow {
            required property int index
            required property Plugin modelData

            plugin: modelData
            y: roots.y - (index + 1) * tree.branchHeight
            width: tree.width - 12
            height: tree.branchHeight
            // 18 is the place where a branch leaves the trunk
            trunkWidth: tree.trunkWidth(index * tree.branchHeight + 18)
            longTwig: index % 2 === 1
            grown: index < tree.branches
            startAllowed: tree.startAllowed
            asking: tree.asked === plugin
            onSettingsClicked: tree.settingsClicked(plugin)
            onStopClicked: tree.asked = plugin
            onCancelClicked: tree.asked = null
        }
    }

    // Trunk, in front of the branches
    Shape {
        y: roots.y
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillColor: Theme.tree
            startX: 35.5
            startY: -12

            PathLine {
                x: 42 - tree.endWidth
                y: tree.endWidth - tree.trunkHeight
            }

            PathArc {
                x: 42 + tree.endWidth
                y: tree.endWidth - tree.trunkHeight
                radiusX: tree.endWidth
                radiusY: tree.endWidth
            }

            PathLine {
                x: 48.5
                y: -12
            }
        }
    }

    CellBody {
        id: roots

        y: tree.contentHeight - tree.rootsHeight
    }

    Column {
        id: empty

        visible: tree.found === 0
        x: 102
        y: tree.contentHeight - height - 26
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
