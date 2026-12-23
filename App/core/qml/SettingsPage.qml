import QtQuick
import QtQuick.Layouts

// Settings of the core, for now only a button that closes the program
Item {
    id: page

    // True when the question "Quit Yggdrasil?" is shown
    property bool asking: false

    implicitHeight: 66

    // The question must not wait here when the page is opened again
    onVisibleChanged: asking = false

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.divider
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        spacing: 8

        TextButton {
            visible: !page.asking
            text: "Quit Yggdrasil"
            onClicked: page.asking = true
        }

        Text {
            visible: page.asking
            Layout.fillWidth: true
            text: "Quit Yggdrasil?"
            color: Theme.text
            font.bold: true
        }

        TextButton {
            visible: page.asking
            warning: true
            text: "Quit"
            // Qt.quit() would first ask the window, and the window only hides
            onClicked: Qt.exit(0)
        }

        TextButton {
            visible: page.asking
            text: "Cancel"
            onClicked: page.asking = false
        }
    }
}
