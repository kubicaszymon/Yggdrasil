import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

// A branch of the tree with the name of a plugin and its buttons
Item {
    id: row

    required property Plugin plugin
    property bool grown: false
    property bool startAllowed: true
    // Shows the question "Stop ...?" instead of the name
    property bool asking: false

    // Visible part of the branch, from 0 to 1
    property real branchLength: grown ? 1 : 0
    property color branchColor: {
        if (plugin.error !== "")
            return Theme.warning;
        return plugin.alive ? Theme.tree : Theme.branch;
    }

    signal settingsClicked
    signal stopClicked
    signal cancelClicked

    opacity: grown ? 1 : 0

    Behavior on branchLength {
        GrowAnimation {
            duration: 450
        }
    }

    Behavior on branchColor {
        ColorAnimation {
            duration: 300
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
            strokeColor: row.branchColor
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            trim.end: row.branchLength

            PathSvg {
                path: "M4 45C6 30 16 24 30 24C47 24 50 7 38 7C29 7 29 18 37 17"
            }
        }
    }

    RowLayout {
        anchors.left: branch.right
        anchors.right: parent.right
        height: parent.height
        spacing: row.asking ? 8 : 4

        Column {
            Layout.fillWidth: true
            spacing: 4

            Text {
                width: parent.width
                text: row.asking ? "Stop " + row.plugin.name + "?" : row.plugin.name
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                maximumLineCount: row.asking ? 2 : 1
                elide: Text.ElideRight
                color: Theme.text
                font.pixelSize: 18
                font.bold: true
            }

            Text {
                visible: !row.asking && text !== ""
                width: parent.width
                text: {
                    switch (row.plugin.status) {
                    case Plugin.Starting:
                        return "Starting";
                    case Plugin.Running:
                        if (row.plugin.restarts === 0)
                            return "Running";
                        return "Running, " + row.plugin.restarts + (row.plugin.restarts === 1 ? " restart" : " restarts");
                    case Plugin.Stopping:
                        return "Stopping";
                    case Plugin.Stuck:
                        return "Does not close";
                    default:
                        return row.plugin.error;
                    }
                }
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: row.plugin.error !== "" ? Theme.warning : Theme.softText
                font.pixelSize: 15
            }
        }

        // It has no hint, because after Stop the mouse is just above it.
        IconButton {
            visible: !row.asking && row.startAllowed && row.plugin.status !== Plugin.Broken
            enabled: row.plugin.status !== Plugin.Stopping
            Accessible.name: "Settings of " + row.plugin.name
            icon.source: "../assets/icons/gear.svg"
            onClicked: row.settingsClicked()
        }

        TextButton {
            visible: row.startAllowed && row.plugin.status === Plugin.Stopped
            highlighted: true
            text: "Start"
            onClicked: row.plugin.start()
        }

        TextButton {
            id: stopButton

            visible: !row.asking && (enabled || row.plugin.status === Plugin.Stopping)
            enabled: row.plugin.canStop
            text: "Stop"
            onClicked: row.stopClicked()
        }

        TextButton {
            visible: row.plugin.status === Plugin.Stuck
            warning: true
            text: "Force stop"
            onClicked: row.plugin.forceStop()
        }

        // Buttons of the question
        TextButton {
            visible: row.asking
            warning: true
            text: "Stop"
            onClicked: row.plugin.stop()
        }

        TextButton {
            visible: row.asking
            text: "Cancel"
            onClicked: row.cancelClicked()
            // Enter pressed by accident must not stop anything
            onVisibleChanged: {
                if (visible)
                    forceActiveFocus(stopButton.focusReason);
            }
        }
    }
}
