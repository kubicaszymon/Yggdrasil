import QtQuick
import Yggdrasil.Ui

// Main window of Acquisition. X only hides it, the plugin works on.
Window {
    id: window

    required property SourceFinder sources
    // Null again when the source disappears
    property Source chosen: null
    property bool noteShown: false

    width: 900
    height: 452
    minimumWidth: 620
    minimumHeight: 300
    title: "Acquisition"
    color: Theme.background

    onClosing: close => {
        close.accepted = false;
        hide();
        if (!noteShown)
            tray.showMessage("Acquisition is still running", "Click its icon next to the clock to show the window. To end it, click Stop in Yggdrasil.");
        noteShown = true;
    }

    // The first search starts by itself, before anything is shown
    Component.onCompleted: {
        sources.search();
        visible = true;
    }

    Tray {
        id: tray

        onClicked: showWindow(window)
    }

    SourceBar {
        id: bar

        width: 299
        height: parent.height
        sources: window.sources
        chosen: window.chosen
        onSourceClicked: source => window.chosen = source
    }

    Rectangle {
        id: divider

        anchors.left: bar.right
        width: 1
        height: parent.height
        color: Theme.divider
    }

    // Right side, what is known about the chosen source
    Item {
        anchors.left: divider.right
        anchors.leftMargin: 24
        anchors.right: parent.right
        anchors.rightMargin: 24
        height: parent.height

        Column {
            y: 15
            width: parent.width
            spacing: 6
            visible: window.chosen !== null

            Text {
                width: parent.width
                text: window.chosen?.name ?? ""
                textFormat: Text.PlainText
                maximumLineCount: 1
                elide: Text.ElideRight
                color: Theme.text
                font.pixelSize: 24
                font.bold: true
            }

            Text {
                width: parent.width
                text: window.chosen ? window.chosen.kind + ", " + window.chosen.address : ""
                textFormat: Text.PlainText
                maximumLineCount: 1
                elide: Text.ElideRight
                color: Theme.softText
                font.pixelSize: 15
            }
        }

        Column {
            readonly property bool nothingFound: bar.empty && !window.sources.searching

            anchors.centerIn: parent
            spacing: 10
            visible: window.chosen === null

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: parent.nothingFound
                text: "No devices found"
                color: Theme.text
                font.pixelSize: 20
                font.bold: true
            }

            Text {
                width: 270
                text: {
                    if (parent.nothingFound)
                        return "Check that the device is on and in the same network as this computer.";
                    return bar.empty ? "" : "Choose a source on the left.";
                }
                wrapMode: Text.Wrap
                lineHeight: 1.35
                horizontalAlignment: Text.AlignHCenter
                color: Theme.softText
                font.pixelSize: 15
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                topPadding: 6
                spacing: 8
                visible: parent.nothingFound

                TextButton {
                    text: "Refresh"
                    onClicked: window.sources.search()
                }

                TextButton {
                    text: "Add address"
                    enabled: !bar.addingAddress
                    onClicked: bar.addingAddress = true
                }
            }
        }
    }
}
