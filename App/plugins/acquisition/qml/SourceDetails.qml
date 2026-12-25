pragma ComponentBehavior: Bound

import QtQuick
import Yggdrasil.Ui

// Name of a source and a form with its settings
Item {
    id: details

    // Null when the source disappears
    property Source source: null

    onSourceChanged: form.contentY = 0

    Column {
        x: 24
        y: 15
        width: parent.width - 48
        spacing: 6

        Text {
            width: parent.width
            text: details.source?.name ?? ""
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 24
            font.bold: true
        }

        Text {
            width: parent.width
            text: details.source ? details.source.kind + ", " + details.source.address : ""
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            color: Theme.softText
            font.pixelSize: 15
        }
    }

    ScrollColumn {
        id: form

        y: 63
        width: parent.width
        height: parent.height - y

        Column {
            x: 24
            width: Math.min(form.width - 48, 720)
            topPadding: 16
            spacing: 18

            Repeater {
                model: details.source?.settings ?? []

                SettingSection {
                    required property Setting modelData

                    width: parent.width
                    setting: modelData
                }
            }
        }
    }
}
