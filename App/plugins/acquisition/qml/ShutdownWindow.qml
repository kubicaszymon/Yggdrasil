import QtQuick
import Yggdrasil.Ui

// Asks what to do when a device does not stop before the end of the plugin
Window {
    id: window

    required property Shutdown shutdown
    readonly property list<string> devices: shutdown.devices
    readonly property bool many: devices.length > 1
    readonly property int contentHeight: content.implicitHeight + 38

    // The limits also give the size. Windows would refuse a separate height that
    // changes before them.
    minimumWidth: 420
    maximumWidth: 420
    minimumHeight: contentHeight
    maximumHeight: contentHeight
    // The main window can be hidden, so this one does not belong to it
    transientParent: null
    // Above all other windows and without X, because an answer is needed
    flags: Qt.Window | Qt.CustomizeWindowHint | Qt.WindowTitleHint | Qt.WindowStaysOnTopHint
    visible: shutdown.asking
    title: "Acquisition"
    color: Theme.background

    // Alt+F4 works also without X
    onClosing: close => close.accepted = false

    Column {
        id: content

        x: 20
        y: 18
        width: 380
        spacing: 10

        Text {
            width: parent.width
            text: {
                const names = window.devices;
                if (!window.many)
                    return names.join() + " does not answer";
                return names.slice(0, -1).join(", ") + " and " + names[names.length - 1] + " do not answer";
            }
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            color: Theme.text
            font.pixelSize: 20
            font.bold: true
        }

        Text {
            width: parent.width
            text: window.many ? "They may still be working. Try again when they are back in the network, or turn them off by hand." : "It may still be working. Try again when it is back in the network, or turn it off by hand."
            wrapMode: Text.Wrap
            lineHeight: 1.35
            color: Theme.softText
            font.pixelSize: 15
        }

        Row {
            anchors.right: parent.right
            topPadding: 6
            spacing: 8

            TextButton {
                width: 90
                focus: true
                text: window.shutdown.trying ? "Trying" : "Try again"
                enabled: !window.shutdown.trying
                // The text must be easy to read also during the try
                opacity: enabled ? 1 : 0.6
                onClicked: window.shutdown.tryAgain()
            }

            TextButton {
                warning: true
                text: "Close anyway"
                onClicked: Qt.exit(0)
            }
        }
    }
}
