import QtQuick

// Ring around a button that was chosen with the keyboard
Rectangle {
    anchors.fill: parent
    anchors.margins: -4
    radius: (parent as Rectangle).radius + 4
    color: "transparent"
    border.width: 2
    border.color: Theme.tree
}
