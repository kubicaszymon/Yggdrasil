import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Title of a page that stands in the place of the list, with a way back
RowLayout {
    id: title

    required property string text

    signal back

    spacing: 2

    Shortcut {
        sequence: "Esc"
        onActivated: title.back()
    }

    SmallIconButton {
        text: "Back"
        icon.source: "../assets/icons/back.svg"
        onClicked: title.back()
    }

    Text {
        text: title.text
        color: Theme.softText
        font.pixelSize: 15
    }
}
