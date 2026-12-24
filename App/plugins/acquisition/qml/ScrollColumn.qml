import QtQuick
import QtQuick.Controls.Basic

// Rows that can be scrolled when they do not fit
Flickable {
    default property alias rows: column.data

    contentHeight: column.height + 8
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    ScrollBar.vertical: ScrollBar {}

    Column {
        id: column

        width: parent.width
    }
}
