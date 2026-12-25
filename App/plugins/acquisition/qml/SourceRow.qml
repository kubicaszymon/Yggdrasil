import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// One source on the list
ListRow {
    id: row

    required property Source source

    implicitHeight: 54
    horizontalPadding: 16
    text: source.name

    contentItem: RowLayout {
        spacing: 12

        // Full when the device sends its data
        Rectangle {
            readonly property bool full: row.source.state === "streaming"

            implicitWidth: 12
            implicitHeight: 12
            radius: 6
            color: full ? Theme.tree : "transparent"
            border.width: 2
            border.color: full ? Theme.tree : Theme.border
        }

        Column {
            Layout.fillWidth: true
            spacing: 4

            Text {
                width: parent.width
                text: row.source.name
                textFormat: Text.PlainText
                maximumLineCount: 1
                elide: Text.ElideRight
                color: Theme.text
                font.pixelSize: 18
                font.bold: true
            }

            Text {
                width: parent.width
                text: row.source.stateName
                textFormat: Text.PlainText
                maximumLineCount: 1
                elide: Text.ElideRight
                color: Theme.softText
                font.pixelSize: 15
            }
        }

        Text {
            Layout.maximumWidth: 100
            text: row.source.type
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignRight
            color: Theme.softText
            font.pixelSize: 15
        }
    }
}
