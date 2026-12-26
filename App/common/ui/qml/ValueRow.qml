pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Name on the left and its value on the right, a list of names can go under
// them. What has changed is marked.
ColumnLayout {
    id: row

    required property string name
    property string value: ""
    // The value has the color of a warning
    property bool warning: false
    property list<string> details: []
    // The same two before a change
    property string oldValue: value
    property list<string> oldDetails: details
    readonly property bool changed: oldValue !== value
    // The details that are gone stay in their old places
    readonly property list<string> allDetails: {
        const all = [...details];
        let place = 0;
        for (const name of oldDetails) {
            const found = all.indexOf(name);
            if (found === -1)
                all.splice(place, 0, name);
            place = (found === -1 ? place : found) + 1;
        }
        return all;
    }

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
            visible: row.changed
            text: "was " + row.oldValue
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignRight
            color: Theme.softText
            font.pixelSize: 15
        }

        Text {
            Layout.fillWidth: !row.changed
            // The name and the old value need some place too
            Layout.maximumWidth: row.changed ? row.width * 0.6 : Infinity
            text: row.value
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignRight
            color: row.warning || row.changed ? Theme.warning : Theme.text
            font.bold: true
        }
    }

    // Every name stays in one line, a long text would divide "AFz/GND"
    Flow {
        id: names

        Layout.fillWidth: true
        visible: row.allDetails.length > 0
        // At once, because a window can have the height of its content
        onWidthChanged: forceLayout()

        Repeater {
            model: row.allDetails

            Text {
                required property string modelData
                readonly property bool gone: !row.details.includes(modelData)
                readonly property bool added: !row.oldDetails.includes(modelData)

                width: Math.min(implicitWidth, names.width)
                height: 21
                rightPadding: 8
                text: modelData
                textFormat: Text.PlainText
                maximumLineCount: 1
                elide: Text.ElideRight
                color: gone || added ? Theme.warning : Theme.softText
                font.pixelSize: 15
                font.strikeout: gone
            }
        }
    }
}
