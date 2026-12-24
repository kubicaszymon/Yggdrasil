import QtQuick
import QtQuick.Controls.Basic

// Field for a whole number, it is empty for 0
TextField {
    id: field

    // The saved number. It is shown again when the new one is not accepted.
    required property int number

    signal entered(number: int)

    implicitWidth: 86
    implicitHeight: 38
    leftPadding: 10
    rightPadding: 10
    text: shown()
    color: Theme.text
    placeholderTextColor: Theme.softText
    maximumLength: 5
    validator: RegularExpressionValidator {
        regularExpression: /[0-9]*/
    }

    background: Rectangle {
        radius: 4
        color: Theme.field
        border.width: field.activeFocus ? 3 : 1
        border.color: field.activeFocus ? Theme.tree : Theme.border
    }

    onEditingFinished: {
        entered(Number(text));
        text = Qt.binding(shown);
    }

    function shown(): string {
        return number === 0 ? "" : String(number);
    }
}
