import QtQuick
import QtQuick.Controls.Basic
import Yggdrasil.Ui

// Row of a list that can be clicked
AbstractButton {
    id: row

    property bool chosen: false

    background: Rectangle {
        color: row.chosen ? Theme.hover : Qt.alpha(Theme.hover, row.hovered && row.enabled ? 0.5 : 0)

        FocusRing {
            // The row has no edge of its own, so no gap is needed
            anchors.margins: 0
            radius: 0
            visible: row.visualFocus
        }
    }
}
