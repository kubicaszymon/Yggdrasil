import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Name of a setting and under it all its options
Column {
    id: section

    required property Setting setting

    component SmallButton: TextButton {
        implicitWidth: implicitContentWidth + leftPadding + rightPadding
        implicitHeight: 30
        horizontalPadding: 11
        font.pixelSize: 15
    }

    spacing: setting.many ? 8 : 6

    RowLayout {
        width: parent.width
        height: section.setting.many ? 30 : 24
        spacing: 0

        Text {
            Layout.fillWidth: true
            Layout.maximumWidth: Math.ceil(implicitWidth)
            text: section.setting.name
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            color: Theme.text
        }

        Text {
            visible: section.setting.unit !== ""
            text: ", " + section.setting.unit
            textFormat: Text.PlainText
            color: Theme.softText
        }

        Text {
            Layout.leftMargin: 6
            visible: section.setting.many
            text: section.setting.chosenCount + " of " + section.setting.options.length
            color: Theme.softText
        }

        // Moves the buttons to the right
        Item {
            Layout.fillWidth: true
        }

        SmallButton {
            visible: section.setting.many
            text: "All"
            onClicked: section.setting.setAll(true)
        }

        SmallButton {
            Layout.leftMargin: 8
            visible: section.setting.many
            text: "None"
            onClicked: section.setting.setAll(false)
        }
    }

    OptionGrid {
        width: parent.width
        tiles: section.setting.many
        options: section.setting.options
        chosen: section.setting.chosen
        onClicked: option => section.setting.click(option)
    }
}
