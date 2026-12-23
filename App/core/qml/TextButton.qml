import QtQuick
import QtQuick.Controls.Basic

// Button with a text, the warning one is used where something stops
Button {
    id: button

    property bool warning: false

    implicitWidth: Math.max(68, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: 38
    horizontalPadding: 13
    font.bold: true

    contentItem: Text {
        text: button.text
        font: button.font
        color: button.warning ? Theme.warningText : Theme.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 4
        color: {
            if (button.warning)
                return button.hovered ? Theme.warningHover : Theme.warning;
            return button.hovered ? Theme.hover : "transparent";
        }
        border.width: button.visualFocus ? 3 : 1
        border.color: {
            if (button.visualFocus)
                return "white";
            return button.warning ? color : Theme.border;
        }
    }
}
