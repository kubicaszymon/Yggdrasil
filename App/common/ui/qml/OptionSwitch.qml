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
            width: parent.width - parent.rightPadding
            // Without the space under the last line
            height: contentHeight - 3
            text: option.hint
            wrapMode: Text.Wrap
            lineHeight: 1.2
            color: Theme.softText
            font.pixelSize: 15
        }
    }

    indicator: Rectangle {
        x: option.width - width
        // Next to the name, also when the hint has more lines
        y: 7
        width: 44
        height: 24
        radius: 12
        color: option.checked ? Theme.tree : Theme.divider

        FocusRing {
            visible: option.visualFocus
        }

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
