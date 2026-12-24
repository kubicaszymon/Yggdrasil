import QtQuick

// The window and the tree move in the same way
NumberAnimation {
    duration: 350
    easing.type: Easing.Bezier
    easing.bezierCurve: [0.3, 0, 0.2, 1, 1, 1]
}
