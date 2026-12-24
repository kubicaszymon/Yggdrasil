import QtQuick
import QtQuick.Controls.Basic

// Name of an option with a hint under it and a switch on the right
Switch {
    id: option

    required property string hint

    padding: 0
    spacing: 12
    font.bold: true

    contentItem: Column {
        rightPadding: option.indicator.width + option.spacing
        spacing: 5

        Text {
            text: option.text
            color: Theme.text
            font: option.font
        }

        Text {
            text: option.hint
            color: Theme.softText
            font.pixelSize: 15
        }
    }

    indicator: Rectangle {
        x: option.width - width
        anchors.verticalCenter: parent?.verticalCenter
        width: 44
        height: 24
        radius: 12
        color: option.checked ? Theme.tree : Theme.divider
        border.width: option.visualFocus ? 3 : 0
        border.color: "white"

        Rectangle {
            x: option.checked ? 23 : 3
            y: 3
            width: 18
            height: 18
            radius: 9
            color: option.checked ? Theme.background : Theme.softText

            Behavior on x {
                NumberAnimation {
                    duration: 120
                }
            }
        }
    }
}
