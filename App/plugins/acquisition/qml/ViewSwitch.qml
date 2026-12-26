pragma ComponentBehavior: Bound

import QtQuick
import Yggdrasil.Ui

// Two icons, they show the electrodes on the head or as tiles
Rectangle {
    id: views

    required property bool head

    signal clicked(head: bool)

    component ViewButton: IconButton {
        id: view

        required property bool chosen

        y: 3
        implicitWidth: 32
        implicitHeight: 26
        padding: 0
        icon.width: 22
        icon.height: 22
        icon.color: {
            if (chosen)
                return Theme.background;
            return hovered ? Theme.text : Theme.softText;
        }
        // The ring is drawn over the neighbour
        z: visualFocus ? 1 : 0

        background: Rectangle {
            radius: 3
            color: {
                if (view.chosen)
                    return Theme.tree;
                return view.hovered ? Theme.hover : "transparent";
            }

            FocusRing {
                visible: view.visualFocus
            }
        }
    }

    implicitWidth: 70
    implicitHeight: 32
    radius: 4
    color: Theme.field
    border.color: Theme.border

    ViewButton {
        x: 3
        text: "Head"
        icon.source: "../assets/icons/head.svg"
        chosen: views.head
        onClicked: views.clicked(true)
    }

    ViewButton {
        x: 35
        text: "Tiles"
        icon.source: "../assets/icons/tiles.svg"
        chosen: !views.head
        onClicked: views.clicked(false)
    }
}
