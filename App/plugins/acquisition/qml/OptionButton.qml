import QtQuick
import QtQuick.Controls.Basic
import Yggdrasil.Ui

// One option of a setting, filled when it is chosen
AbstractButton {
    id: option

    required property bool chosen
    // A tile has its own border, otherwise it is a part of a bar
    required property bool tile
    property real radius: tile ? 4 : 3
    readonly property color textColor: {
        if (chosen)
            return Theme.background;
        return hovered ? Theme.text : Theme.softText;
    }

    horizontalPadding: 2
    font.pixelSize: tile ? 15 : 17
    font.bold: chosen
    // The ring is drawn over the neighbours
    z: visualFocus ? 1 : 0

    contentItem: Text {
        text: option.text
        textFormat: Text.PlainText
        font: option.font
        maximumLineCount: 1
        elide: Text.ElideRight
        color: option.textColor
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: option.radius
        color: {
            // A click on the chosen part of a bar changes nothing
            if (option.chosen)
                return option.tile && option.hovered ? Theme.treeHover : Theme.tree;
            if (option.hovered)
                return Theme.hover;
            return option.tile ? Theme.background : "transparent";
        }
        border.width: option.tile ? 1 : 0
        border.color: option.chosen ? color : Theme.border

        FocusRing {
            visible: option.visualFocus
        }
    }
}
