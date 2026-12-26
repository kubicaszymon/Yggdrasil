pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Name on the left and its value on the right, a list of names can go under them
ColumnLayout {
    id: row

    required property string name
    property string value: ""
    // The value has the color of a warning
    property bool warning: false
    property list<string> details: []

    spacing: 11

    RowLayout {
        spacing: 16

        Text {
            Layout.fillWidth: true
            Layout.maximumWidth: Math.ceil(implicitWidth)
            text: row.name
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            color: Theme.text
        }

        Text {
            Layout.fillWidth: true
            text: row.value
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignRight
            color: row.warning ? Theme.warning : Theme.text
            font.bold: true
        }
    }

    // Every name stays in one line, a long text would divide "AFz/GND"
    Flow {
        id: names

        Layout.fillWidth: true
        visible: row.details.length > 0
        // At once, because a window can have the height of its content
        onWidthChanged: forceLayout()

        Repeater {
            model: row.details

            Text {
                required property string modelData

                width: Math.min(implicitWidth, names.width)
                height: 21
                rightPadding: 8
                text: modelData
                textFormat: Text.PlainText
                maximumLineCount: 1
                elide: Text.ElideRight
                color: Theme.softText
                font.pixelSize: 15
            }
        }
    }
}
