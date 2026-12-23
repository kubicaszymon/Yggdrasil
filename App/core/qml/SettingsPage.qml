import QtQuick
import QtQuick.Layouts

// Settings of the core, so far only Quit
ColumnLayout {
    id: page

    // Number of plugins that Quit has to close
    required property int aliveCount
    // True when the question about quitting is shown
    property bool asking: false

    signal quitClicked

    spacing: 0

    // The question must not wait here when the page is opened again
    onVisibleChanged: asking = false

    Item {
        Layout.fillHeight: true
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 1
        color: Theme.divider
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        Layout.preferredHeight: 65
        spacing: 8

        TextButton {
            visible: !page.asking
            text: "Quit Yggdrasil"
            onClicked: page.asking = true
        }

        Text {
            visible: page.asking
            Layout.fillWidth: true
            text: {
                if (page.aliveCount === 0)
                    return "Quit Yggdrasil?";
                return "Quit and stop " + page.aliveCount + (page.aliveCount === 1 ? " plugin?" : " plugins?");
            }
            color: Theme.text
            font.bold: true
        }

        TextButton {
            visible: page.asking
            warning: true
            text: "Quit"
            onClicked: page.quitClicked()
        }

        TextButton {
            visible: page.asking
            text: "Cancel"
            onClicked: page.asking = false
        }
    }
}
