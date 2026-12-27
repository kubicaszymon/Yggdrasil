import QtQuick
import Yggdrasil.Ui

// One source in the menu of its group
Item {
    id: line

    required property string name
    required property bool lost

    implicitWidth: Math.max(180, nameText.x + nameText.width + 22 + stateText.implicitWidth + 8)
    implicitHeight: 28

    Rectangle {
        x: 8
        anchors.verticalCenter: parent.verticalCenter
        width: 8
        height: 8
        radius: 4
        color: line.lost ? Theme.warning : Theme.tree
    }

    Text {
        id: nameText

        x: 25
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(implicitWidth, 400)
        text: line.name
        textFormat: Text.PlainText
        maximumLineCount: 1
        elide: Text.ElideRight
        color: Theme.text
        font.pixelSize: 15
    }

    Text {
        id: stateText

        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        text: line.lost ? "No signal" : ""
        color: Theme.warning
        font.pixelSize: 14
    }
}
