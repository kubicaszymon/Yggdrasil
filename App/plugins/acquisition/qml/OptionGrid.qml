pragma ComponentBehavior: Bound

import QtQuick
import Yggdrasil.Ui

// Options in equal columns, they look like tiles or like parts of one bar
Rectangle {
    id: grid

    required property bool tiles
    required property list<string> options
    // One value for every option
    required property list<bool> chosen

    readonly property int edge: tiles ? 0 : 3
    readonly property int gap: tiles ? 5 : 0
    readonly property int spaceForColumns: width - 2 * edge + gap

    // As many columns as fit with the longest name, then rows as even as possible
    readonly property int widest: {
        const margins = tiles ? 8 : 12;
        return options.reduce((most, name) => Math.max(most, Math.ceil(metrics.advanceWidth(name)) + margins), 44);
    }
    readonly property int fitting: Math.max(1, Math.floor(spaceForColumns / (widest + gap)))
    readonly property int rows: Math.ceil(options.length / fitting)
    readonly property int columns: Math.ceil(options.length / rows)

    // Tab goes only to this option, the arrows go to the others
    property int current: 0

    signal clicked(option: int)

    // Whole pixels keep the edges sharp
    function columnStart(column: int): int {
        return Math.round(column * spaceForColumns / columns);
    }

    function move(step: int) {
        buttons.itemAt(current + step)?.forceActiveFocus(Qt.TabFocusReason);
    }

    implicitHeight: 2 * edge + rows * (32 + gap) - gap
    radius: 4
    color: tiles ? "transparent" : Theme.field
    border.width: tiles ? 0 : 1
    border.color: Theme.border

    Keys.onLeftPressed: move(-1)
    Keys.onRightPressed: move(1)
    Keys.onUpPressed: move(-columns)
    Keys.onDownPressed: move(columns)

    FontMetrics {
        id: metrics

        font.pixelSize: grid.tiles ? 15 : 17
        font.bold: true
        // Without it Windows can round the width of every letter
        font.hintingPreference: Font.PreferNoHinting
    }

    Repeater {
        id: buttons

        model: grid.options

        OptionButton {
            required property int index
            required property string modelData
            readonly property int column: index % grid.columns

            x: grid.edge + grid.columnStart(column)
            y: grid.edge + Math.floor(index / grid.columns) * (32 + grid.gap)
            width: grid.columnStart(column + 1) - grid.gap - grid.columnStart(column)
            height: 32
            text: modelData
            tile: grid.tiles
            // Undefined only while the options change
            chosen: grid.chosen[index] ?? false
            focusPolicy: index === grid.current ? Qt.StrongFocus : Qt.ClickFocus
            onClicked: grid.clicked(index)
            onActiveFocusChanged: {
                if (activeFocus)
                    grid.current = index;
            }
        }
    }
}
