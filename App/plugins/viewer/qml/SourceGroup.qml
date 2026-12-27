pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import Yggdrasil.Ui

// One group on the bar, for example EEG. A click on its name shows its sources.
Item {
    id: group

    required property string name
    required property var sources

    implicitWidth: title.width + 24
    implicitHeight: 58

    Button {
        id: title

        x: 12
        y: 6
        height: 17
        padding: 0
        text: group.name
        font.pixelSize: 14
        onClicked: menu.visible ? menu.close() : menu.open()

        contentItem: Row {
            spacing: 5

            // Orange when a source of this group is lost
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 7
                height: 7
                radius: 3.5
                color: group.sources.some(source => source.lost) ? Theme.warning : Theme.tree
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, 200)
                text: title.text
                textFormat: Text.PlainText
                maximumLineCount: 1
                elide: Text.ElideRight
                color: title.hovered || menu.visible ? Theme.text : Theme.softText
                font: title.font
            }

            Image {
                anchors.verticalCenter: parent.verticalCenter
                source: "../assets/icons/down.svg"
                sourceSize: Qt.size(13, 13)
            }
        }

        background: Item {
            Rectangle {
                anchors.fill: parent
                radius: 2
                color: "transparent"

                FocusRing {
                    visible: title.visualFocus
                }
            }
        }

        Popup {
            id: menu

            x: -6
            y: title.height + 3
            // It does not go beyond the window.
            margins: 4
            padding: 4
            // Escape works only with the focus.
            focus: true
            // A click on the title closes it too
            closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

            background: Rectangle {
                radius: 3
                color: Theme.background
                border.color: Theme.border
            }

            contentItem: Column {
                id: list

                // The names stand on the left and the states on the right
                readonly property real rowWidth: Math.max(...rows.children.map(row => row.implicitWidth))

                Text {
                    leftPadding: 8
                    bottomPadding: 3
                    text: "Sources"
                    color: Theme.softText
                    font.pixelSize: 14
                }

                Column {
                    id: rows

                    Repeater {
                        model: group.sources

                        SourceLine {
                            required property var modelData

                            width: list.rowWidth
                            name: modelData.name
                            lost: modelData.lost
                        }
                    }
                }
            }
        }
    }
}
