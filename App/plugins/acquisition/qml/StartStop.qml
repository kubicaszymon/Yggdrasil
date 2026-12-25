import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Start and Stop of a device, Stop asks first
RowLayout {
    id: buttons

    // Null when the device disappears
    required property Source source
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
        visible: (buttons.source?.hasAgent ?? false) && !buttons.working
        enabled: buttons.source?.canStart ?? false
        highlighted: true
        text: "Start"
        onClicked: buttons.source.start()
    }

    TextButton {
        id: stopButton

        visible: buttons.working && !buttons.asking
        enabled: buttons.source?.canStop ?? false
        text: "Stop"
        onClicked: buttons.asking = true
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
