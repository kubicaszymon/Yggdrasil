pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Left side of the window, the list of sources or a page in its place
Item {
    id: bar

    enum Page {
        List,
        Address,
        Settings
    }

    required property SourceFinder sources
    property Source chosen: null
    property int page: SourceBar.List
    // True in a window without the right side, the list says itself that it is empty
    required property bool alone
    readonly property bool empty: devices.count + streams.count === 0
    readonly property bool nothingFound: empty && !sources.searching
    readonly property string advice: "Check that the device is on and in the same network as this computer."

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
        visible: bar.page === SourceBar.List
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
                onClicked: bar.page = SourceBar.Address
            }

            SmallIconButton {
                text: "Settings"
                icon.source: "../assets/icons/gear.svg"
                onClicked: bar.page = SourceBar.Settings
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

            Column {
                x: 16
                width: rows.width - 40
                topPadding: 14
                spacing: 8
                visible: bar.alone && bar.nothingFound

                Text {
                    text: "No devices found"
                    color: Theme.text
                    font.pixelSize: 18
                    font.bold: true
                }

                Text {
                    width: parent.width
                    text: bar.advice
                    wrapMode: Text.Wrap
                    lineHeight: 1.35
                    color: Theme.softText
                    font.pixelSize: 15
                }
            }
        }
    }

    Loader {
        anchors.fill: parent
        active: bar.page === SourceBar.Address

        sourceComponent: AddressPage {
            sources: bar.sources
            onClosed: bar.page = SourceBar.List
            onConnected: source => {
                bar.page = SourceBar.List;
                bar.sourceClicked(source);
            }
        }
    }

    Loader {
        anchors.fill: parent
        active: bar.page === SourceBar.Settings

        sourceComponent: SettingsPage {
            sources: bar.sources
            onClosed: bar.page = SourceBar.List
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
