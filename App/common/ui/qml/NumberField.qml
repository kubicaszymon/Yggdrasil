import QtQuick

// Field for a whole number, it is empty for 0
InputField {
    id: field

    // The saved number. It is shown again when the new one is not accepted.
    required property int number

    signal entered(number: int)

    implicitWidth: 86
    text: shown()
    maximumLength: 5
    validator: RegularExpressionValidator {
        regularExpression: /[0-9]*/
    }

    onEditingFinished: {
        entered(Number(text));
        text = Qt.binding(shown);
    }

    function shown(): string {
        return number === 0 ? "" : String(number);
    }
}
