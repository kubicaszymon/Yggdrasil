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

        // Empty ring, because nothing is received yet
        Rectangle {
            implicitWidth: 12
            implicitHeight: 12
            radius: 6
            color: "transparent"
            border.width: 2
            border.color: Theme.border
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
                // "ready" is shown as "Ready"
                text: row.source.state.charAt(0).toUpperCase() + row.source.state.slice(1)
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
