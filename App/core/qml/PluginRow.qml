pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import Yggdrasil.Ui

// A branch of the tree with the name of a plugin and its buttons
Item {
    id: row

    required property Plugin plugin
    property bool grown: false
    property bool startAllowed: true
    // Shows the question "Stop ...?" instead of the name
    property bool asking: false

    // Middle of the trunk, and half of its width where the branch comes out.
    // The width is 0 when the trunk ends under this place.
    readonly property real trunkX: 42
    property real trunkWidth: 0
    property bool longTwig: false

    // Visible part of the branch, from 0 to 1
    property real branchLength: grown ? 1 : 0
    property color branchColor: {
        if (plugin.error !== "")
            return Theme.warning;
        return plugin.alive ? Theme.tree : Theme.branch;
    }

    // Full synapse when true, empty ring when the plugin is stopped
    readonly property bool lit: plugin.alive || plugin.error !== ""

    signal settingsClicked
    signal stopClicked
    signal cancelClicked

    // The corners lie on the edge of the trunk, so they depend on its width
    function corners(): string {
        const right = trunkX + trunkWidth;
        const rightY = 66.4 - 0.75 * right;
        const left = trunkX - trunkWidth;
        const leftY = (longTwig ? 1.8 : 3.9) + 0.83 * left;
        return `M${right - 1} ${rightY + 2}L${right - 1} ${rightY - 3.2}L${right} ${rightY - 3.2}` +
               `Q${right + 0.4} ${rightY - 1.3} ${right + 3.6} ${rightY - 2.4}L${right + 2} ${rightY + 2}Z` +
               `M${left + 1} ${leftY + 2}L${left + 1} ${leftY - 6.3}L${left} ${leftY - 6.3}` +
               `Q${left - 0.6} ${leftY - 2.8} ${left - 5} ${leftY - 4.2}L${left - 2} ${leftY + 1}Z`;
    }

    opacity: grown ? 1 : 0

    // End of a branch, it appears when the branch has grown
    component Synapse: Rectangle {
        height: width
        radius: width / 2
        scale: Math.max(0, 3 * row.branchLength - 2)
        color: row.lit ? row.branchColor : Theme.background
        border.color: row.branchColor
        border.pixelAligned: false
    }

    // The branch waits a moment until the trunk is high enough
    Behavior on branchLength {
        SequentialAnimation {
            PauseAnimation {
                duration: 150
            }

            GrowAnimation {
                duration: 450
            }
        }
    }

    Behavior on branchColor {
        ColorAnimation {
            duration: 300
        }
    }

    Behavior on opacity {
        SequentialAnimation {
            PauseAnimation {
                duration: 150
            }

            NumberAnimation {
                duration: 250
            }
        }
    }

    // The branch comes out of the trunk to both sides
    Item {
        id: visiblePart

        x: row.trunkX - 26 * row.branchLength
        width: 64 * row.branchLength
        // The branch joins the trunk a little under the row
        height: 60
        clip: true

        Shape {
            x: -visiblePart.x
            preferredRendererType: Shape.CurveRenderer

            // Long branch on the right, twig on the left
            ShapePath {
                strokeWidth: -1
                fillColor: row.branchColor

                PathSvg {
                    path: "M45 59C45.6 34.7 53.3 26.1 78 24.6L78 21.4C64.5 21.9 51 24 43.5 35.7Q41.8 38.2 39.2 36.5" +
                          (row.longTwig ? "L33.8 29.7C30.1 26.9 26.6 23.7 22.5 21.2L21.5 22.8C35.6 31.9 40.7 41.4 39 59Z"
                                        : "C36 33.1 31.8 30.8 28.6 27.3L27.2 28.4C41.1 40.8 38.6 40.8 39 59Z")
                }
            }

            // Rounded corners between the trunk and the branch
            ShapePath {
                strokeWidth: -1
                fillColor: row.trunkWidth > 0 ? row.branchColor : "transparent"

                PathSvg {
                    path: row.corners()
                }
            }
        }
    }

    // The plugin
    Synapse {
        x: 79 - width / 2
        y: 23 - height / 2
        width: 13.2
        border.width: 2.6

        Rectangle {
            visible: row.lit
            anchors.centerIn: parent
            width: 21
            height: 21
            radius: width / 2
            color: row.branchColor
            opacity: 0.2
        }
    }

    // End of the twig, only a decoration
    Synapse {
        x: (row.longTwig ? 20.4 : 26.4) - width / 2
        y: (row.longTwig ? 20.2 : 26.2) - height / 2
        width: 6
        border.width: 1.7
    }

    RowLayout {
        anchors.left: parent.left
        anchors.leftMargin: 102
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
                visible: !row.asking
                width: parent.width
                text: {
                    switch (row.plugin.status) {
                    case Plugin.Stopped:
                        // After a crash the reason is shown instead
                        return row.plugin.error || "Stopped";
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
