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

        // Full when the data comes to this computer or is lost
        Rectangle {
            readonly property bool full: row.source.receiving || row.source.lost
            readonly property color fullColor: row.source.lost ? Theme.warning : Theme.tree

            implicitWidth: 12
            implicitHeight: 12
            radius: 6
            color: full ? fullColor : "transparent"
            border.width: 2
            border.color: full ? fullColor : Theme.border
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
                color: row.source.lost ? Theme.warning : Theme.softText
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
