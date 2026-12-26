import QtQuick
import QtQuick.Controls.Basic

// Field for typing
TextField {
    id: field

    // Something is wrong with the text
    property bool warning: false
    readonly property bool typing: activeFocus && !readOnly

    implicitHeight: 38
    leftPadding: 10
    rightPadding: 10
    color: Theme.text
    placeholderTextColor: Theme.softText

    background: Rectangle {
        radius: 4
        color: Theme.field
        border.width: field.typing ? 3 : 1
        border.color: {
            if (field.warning)
                return Theme.warning;
            return field.typing ? Theme.tree : Theme.border;
        }
    }
}
