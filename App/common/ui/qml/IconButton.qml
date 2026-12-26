import QtQuick
import QtQuick.Controls.Basic

// Square button with an icon. Its text is shown only as a hint, a button
// without a text has no hint.
Button {
    id: button

    implicitWidth: 44
    implicitHeight: 44
    display: Button.IconOnly
    icon.width: 24
    icon.height: 24
    icon.color: hovered ? Theme.text : Theme.softText
    // Clearly dimmed when it cannot be clicked
    opacity: enabled ? 1 : 0.3

    background: Rectangle {
        radius: 4
        color: button.hovered ? Theme.hover : "transparent"

        FocusRing {
            // The icon has no edge of its own, so no gap is needed
            anchors.margins: 0
            radius: parent.radius
            visible: button.visualFocus
        }
    }

    // Under the button, because the core shows nothing above its panel
    ToolTip {
        y: button.height + 3
        visible: button.hovered && text !== ""
        delay: 600
        text: button.text
    }
}
