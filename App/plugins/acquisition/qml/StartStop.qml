import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Start and Stop of a device, Stop asks first. Connect and Disconnect of a
// source that streams without a Start here.
RowLayout {
    id: buttons

    // Null when the device disappears
    required property Source source
    readonly property bool hasAgent: source?.hasAgent ?? false
    readonly property bool working: source?.working ?? false
    // Shows the question "Stop ...?" instead of Stop
    property bool asking: false

    spacing: 8

    onSourceChanged: asking = false
    // The device can be stopped from another computer
    onWorkingChanged: asking = false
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
        visible: buttons.hasAgent && !buttons.working
        enabled: buttons.source?.canStart ?? false
        highlighted: true
        text: "Start"
        onClicked: buttons.source.start()
    }

    TextButton {
        id: stopButton

        visible: buttons.hasAgent && buttons.working && !buttons.asking
        enabled: buttons.source?.canStop ?? false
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
