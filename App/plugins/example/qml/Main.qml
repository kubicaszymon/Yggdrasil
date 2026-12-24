import QtQuick
import QtQuick.Controls.Basic

// Window of a plugin that is used only to test the core
Window {
    width: 360
    height: 160
    visible: true
    title: "Example"

    Row {
        anchors.centerIn: parent
        spacing: 12

        Button {
            text: "Hang"
            onClicked: Trouble.hang()
        }

        Button {
            text: "Crash"
            onClicked: Trouble.crash()
        }
    }
}
