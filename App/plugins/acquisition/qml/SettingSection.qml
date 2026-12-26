import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Name of a setting and under it its options
Column {
    id: section

    required property Setting setting
    // The column next to the head is narrow
    required property bool narrow
    // Electrodes on the head are not repeated here
    required property bool onHead

    // Numbers of the options under the name
    readonly property var shown: {
        const places = onHead ? setting.places : [];
        return setting.options.map((name, option) => option).filter(option => !places[option]);
    }

    component SmallButton: TextButton {
        implicitWidth: implicitContentWidth + leftPadding + rightPadding
        implicitHeight: 30
        horizontalPadding: 11
        font.pixelSize: 15
    }

    spacing: {
        if (!setting.many)
            return 6;
        return narrow ? 14 : 8;
    }

    // In the narrow column the buttons are under the name
    GridLayout {
        id: header

        readonly property real half: (width - columnSpacing) / 2

        width: parent.width
        columns: section.narrow ? 2 : 3
        columnSpacing: 8
        rowSpacing: 6

        RowLayout {
            Layout.columnSpan: section.narrow ? 2 : 1
            Layout.preferredHeight: section.setting.many && !section.narrow ? 30 : 24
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
        }

        SmallButton {
            Layout.preferredWidth: section.narrow ? header.half : -1
            visible: section.setting.many
            text: "All"
            onClicked: section.setting.setAll(true)
        }

        SmallButton {
            Layout.preferredWidth: section.narrow ? header.half : -1
            visible: section.setting.many
            text: "None"
            onClicked: section.setting.setAll(false)
        }
    }

    OptionGrid {
        width: parent.width
        visible: section.shown.length > 0
        tiles: section.setting.many
        options: section.shown.map(option => section.setting.options[option])
        chosen: section.shown.map(option => section.setting.chosen[option])
        onClicked: index => section.setting.click(section.shown[index])
    }
}
