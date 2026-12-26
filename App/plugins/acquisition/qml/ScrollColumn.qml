import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Templates as T
import Yggdrasil.Ui

// Rows that can be scrolled when they do not fit
Flickable {
    default property alias rows: column.data

    readonly property T.Control focused: Window.activeFocusItem as T.Control
    readonly property T.Control reached: focused?.visualFocus ? focused : null

    // What was reached with the keyboard goes to the middle, so it is visible
    onReachedChanged: positionViewAtChild(reached, Flickable.AlignVCenter)

    contentHeight: column.height + 8
    boundsBehavior: Flickable.StopAtBounds
    // The mouse clicks in the rows and does not drag them
    acceptedButtons: Qt.NoButton
    clip: true

    ScrollBar.vertical: ScrollBar {
        visible: size < 1

        contentItem: Rectangle {
            implicitWidth: 6
            radius: 3
            color: Theme.border
        }
    }

    Column {
        id: column

        width: parent.width
    }
}
