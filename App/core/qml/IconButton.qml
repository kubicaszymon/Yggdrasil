import QtQuick
import QtQuick.Controls.Basic

// Square button with an icon, its text is shown only as a hint
Button {
    id: button

    implicitWidth: 44
    implicitHeight: 44
    display: Button.IconOnly
    icon.width: 24
    icon.height: 24
    icon.color: hovered ? Theme.text : Theme.softText

    background: Rectangle {
        radius: 4
        color: button.hovered ? Theme.hover : "transparent"
        border.width: button.visualFocus ? 3 : 0
        border.color: "white"
    }

    // Under the button, because nothing is shown above the panel
    ToolTip {
        y: button.height + 3
        visible: button.hovered
        delay: 600
        text: button.text
    }
}
