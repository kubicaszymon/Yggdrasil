import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Yggdrasil.Ui

// One source on the list
AbstractButton {
    id: row

    required property Source source
    property bool chosen: false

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
            text: row.source.type
            textFormat: Text.PlainText
            color: Theme.softText
            font.pixelSize: 15
        }
    }

    background: Rectangle {
        color: row.chosen ? Theme.hover : Qt.alpha(Theme.hover, row.hovered ? 0.5 : 0)

        FocusRing {
            // The row has no edge of its own, so no gap is needed
            anchors.margins: 0
            radius: 0
            visible: row.visualFocus
        }
    }
}
