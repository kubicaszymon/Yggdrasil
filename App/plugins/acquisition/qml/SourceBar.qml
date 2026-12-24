pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import Yggdrasil.Ui

// Left side of the window: Refresh and the list of sources
Item {
    id: bar

    required property SourceList sources
    property Source chosen: null
    readonly property bool empty: list.count === 0

    signal sourceClicked(source: Source)

    TextButton {
        x: 16
        y: 10
        // The same for both texts
        width: 98
        text: enabled ? "Refresh" : "Searching"
        enabled: !bar.sources.searching
        // The text must be easy to read also during the search
        opacity: enabled ? 1 : 0.6
        onClicked: bar.sources.search()
    }

    Rectangle {
        id: divider

        y: 57
        width: parent.width
        height: 1
        color: Theme.divider
    }

    // Shows how much of the search is done
    Rectangle {
        y: 56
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

    Flickable {
        anchors.top: divider.bottom
        anchors.bottom: parent.bottom
        width: parent.width
        contentHeight: rows.height + 16
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        ScrollBar.vertical: ScrollBar {}

        Column {
            id: rows

            y: 8
            width: parent.width

            Repeater {
                id: list

                model: bar.sources

                delegate: SourceRow {
                    width: rows.width
                    chosen: source === bar.chosen
                    onClicked: bar.sourceClicked(source)
                }
            }
        }
    }
}
