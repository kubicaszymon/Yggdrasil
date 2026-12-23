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

    ToolTip.visible: hovered
    ToolTip.delay: 600
    ToolTip.text: text

    background: Rectangle {
        radius: 4
        color: button.hovered ? Theme.hover : "transparent"
        border.width: button.visualFocus ? 3 : 0
        border.color: "white"
    }
}
