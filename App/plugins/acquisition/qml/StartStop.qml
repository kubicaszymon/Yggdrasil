import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Start and Stop of a device, Stop asks first. Connect and Disconnect of a
// source that streams without a Start here. A source that Acquisition searches
// for has only one button.
RowLayout {
    id: buttons

    // Null when the device disappears
    required property Source source
    readonly property bool hasAgent: source?.hasAgent ?? false
    readonly property bool working: source?.working ?? false
    readonly property bool canStop: source?.canStop ?? false
    readonly property bool searching: (source?.lost ?? false) && !source.noData
    // Shows the question "Stop ...?" instead of Stop
    property bool asking: false

    spacing: 8

    onSourceChanged: asking = false
    // The device can be lost or stopped from another computer
    onCanStopChanged: asking = false
    Window.onVisibilityChanged: {
        if (Window.visibility === Window.Hidden)
            asking = false;
    }

    Text {
        Layout.fillWidth: true
        Layout.rightMargin: 8
        visible: buttons.asking
        text: "Stop " + (buttons.source?.name ?? "") + "?"
        textFormat: Text.PlainText
        maximumLineCount: 1
        elide: Text.ElideRight
        color: Theme.text
        font.pixelSize: 18
        font.bold: true
    }

    TextButton {
        readonly property bool canStart: buttons.source?.canStart ?? false

        // A lost device can wait for it too
        visible: buttons.hasAgent && (!buttons.working || canStart)
        enabled: canStart
        highlighted: true
        text: "Start"
        onClicked: buttons.source.start()
    }

    TextButton {
        id: stopButton

        visible: buttons.hasAgent && buttons.working && !buttons.searching && !buttons.asking
        enabled: buttons.canStop
        text: "Stop"
        onClicked: buttons.asking = true
    }

    TextButton {
        readonly property bool connected: buttons.source?.connected ?? false

        visible: (buttons.source?.canConnect ?? false) && !buttons.asking
        highlighted: !connected
        text: connected ? "Disconnect" : "Connect"
        onClicked: buttons.source.connected = !connected
        // With this the second click of a double click does nothing
        onDoubleClicked: {}
    }

    TextButton {
        visible: buttons.searching
        text: "Stop searching"
        onClicked: buttons.source.stopSearching()
    }

    // Buttons of the question
    TextButton {
        visible: buttons.asking
        // The keyboard must not reach it when it is hidden
        enabled: visible
        warning: true
        text: "Stop"
        onClicked: {
            buttons.source.stop();
            buttons.asking = false;
        }
    }

    TextButton {
        visible: buttons.asking
        text: "Cancel"
        onClicked: buttons.asking = false
        // Enter pressed by accident must not stop anything
        onVisibleChanged: {
            if (visible)
                forceActiveFocus(stopButton.focusReason);
        }
    }
}
