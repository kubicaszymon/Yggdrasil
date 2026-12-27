import QtQuick
import Yggdrasil.Ui

// Main window of Display. WindowPlace shows it.
Window {
    id: window

    required property SourceGroups sources
    required property StreamText streamText
    readonly property bool empty: sources.groups.length === 0

    minimumWidth: 800
    minimumHeight: 500
    title: "Display"
    color: Theme.background

    GroupBar {
        width: parent.width
        visible: !window.empty
        sources: window.sources
    }

    // Only until there is a plot
    Text {
        x: 24
        y: 80
        visible: !window.empty
        text: window.streamText.text
        textFormat: Text.PlainText
        color: Theme.text
        font.pixelSize: 16
        lineHeight: 1.3
    }

    Column {
        anchors.centerIn: parent
        spacing: 10
        visible: window.empty

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: window.sources.connected ? "No data yet" : "Waiting for Acquisition"
            color: Theme.text
            font.pixelSize: 20
            font.bold: true
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: window.sources.connected ? "Start a source in Acquisition, it will appear here by itself." : "Start it in Yggdrasil, Display will connect by itself."
            color: Theme.softText
            font.pixelSize: 15
        }
    }
}
