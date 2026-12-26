import QtQuick
import QtQuick.Controls.Basic

// Button with a text. The highlighted one starts something, the warning one is
// used where something stops.
Button {
    id: button

    property bool warning: false

    implicitWidth: Math.max(68, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: 38
    horizontalPadding: 13
    font.bold: true
    // Clearly dimmed when it cannot be clicked
    opacity: enabled ? 1 : 0.3

    contentItem: Text {
        text: button.text
        font: button.font
        color: {
            if (button.warning)
                return Theme.warningText;
            return button.highlighted ? Theme.background : Theme.text;
        }
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 4
        color: {
            // The mouse changes nothing when it cannot be clicked
            const hovered = button.hovered && button.enabled;
            if (button.warning)
                return hovered ? Theme.warningHover : Theme.warning;
            if (button.highlighted)
                return hovered ? Theme.textHover : Theme.text;
            return hovered ? Theme.hover : "transparent";
        }
        border.color: button.warning || button.highlighted ? color : Theme.border

        FocusRing {
            visible: button.visualFocus
        }
    }
}
