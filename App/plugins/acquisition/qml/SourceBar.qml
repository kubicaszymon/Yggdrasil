pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Left side of the window, the list of sources or the page "Add address"
Item {
    id: bar

    required property SourceFinder sources
    property Source chosen: null
    property bool addingAddress: false
    readonly property bool empty: devices.count + streams.count === 0

    signal sourceClicked(source: Source)

    Component {
        id: sourceRow

        SourceRow {
            width: rows.width
            chosen: source === bar.chosen
            onClicked: bar.sourceClicked(source)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        visible: !bar.addingAddress
        spacing: 0

        RowLayout {
            Layout.preferredHeight: 40
            Layout.leftMargin: 16
            Layout.rightMargin: 8
            spacing: 0

            Text {
                Layout.fillWidth: true
                text: bar.sources.searching ? "Searching" : "Devices"
                color: Theme.softText
                font.pixelSize: 15
            }

            SmallIconButton {
                text: "Refresh"
                icon.source: "../assets/icons/refresh.svg"
                enabled: !bar.sources.searching
                onClicked: bar.sources.search()
            }

            SmallIconButton {
                text: "Add address"
                icon.source: "../assets/icons/add.svg"
                onClicked: bar.addingAddress = true
            }
        }

        ScrollColumn {
            id: rows

            Layout.fillWidth: true
            Layout.fillHeight: true

            Repeater {
                id: devices

                model: bar.sources.devices
                delegate: sourceRow
            }

            // Title of the streams
            Item {
                width: rows.width
                height: 46
                visible: streams.count > 0

                Rectangle {
                    y: 10
                    width: parent.width
                    height: 1
                    color: Theme.divider
                }

                Text {
                    x: 16
                    y: 23
                    height: 21
                    text: "Other LSL streams"
                    verticalAlignment: Text.AlignVCenter
                    color: Theme.softText
                    font.pixelSize: 15
                }
            }

            Repeater {
                id: streams

                model: bar.sources.streams
                delegate: sourceRow
            }
        }
    }

    Loader {
        anchors.fill: parent
        active: bar.addingAddress

        sourceComponent: AddressPage {
            sources: bar.sources
            onClosed: bar.addingAddress = false
            onConnected: source => {
                bar.addingAddress = false;
                bar.sourceClicked(source);
            }
        }
    }

    // Shows how much of the search is done
    Rectangle {
        y: 38
        height: 2
        visible: bar.sources.searching
        color: Theme.tree

        NumberAnimation on width {
            running: bar.sources.searching
            from: 0
            to: bar.width
            duration: bar.sources.searchTime
        }
    }
}
