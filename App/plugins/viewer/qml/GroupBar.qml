pragma ComponentBehavior: Bound

import QtQuick
import Yggdrasil.Ui

// The bar at the top, with a group for every kind of data that is there now
Item {
    id: bar

    required property SourceGroups sources

    implicitHeight: 58

    Row {
        Repeater {
            model: bar.sources.groups

            SourceGroup {
                id: group

                required property string modelData
                required property int index

                name: modelData
                sources: bar.sources.sources.filter(source => source.group === name)

                // Between the groups
                Rectangle {
                    y: 9
                    width: 1
                    height: 40
                    visible: group.index > 0
                    color: Theme.divider
                }
            }
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.field
    }
}
