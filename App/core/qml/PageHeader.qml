import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Title of a page and the buttons next to it
Item {
    id: header

    property alias title: titleText.text
    property bool mainPage: true

    signal backClicked
    signal settingsClicked
    signal hideClicked

    implicitHeight: 56

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: header.mainPage ? 20 : 8
        anchors.rightMargin: 8
        anchors.topMargin: 8
        spacing: header.mainPage ? 0 : 4

        IconButton {
            visible: !header.mainPage
            text: "Back to plugins"
            icon.source: "../assets/icons/back.svg"
            onClicked: header.backClicked()
        }

        Text {
            id: titleText

            Layout.fillWidth: true
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.text
            // Only the name of the program has its own font
            font.family: header.mainPage ? "Grenze" : Application.font.family
            font.pixelSize: header.mainPage ? 26 : 24
            font.bold: true
        }

        IconButton {
            visible: header.mainPage
            text: "Settings"
            icon.source: "../assets/icons/gear.svg"
            onClicked: header.settingsClicked()
        }

        IconButton {
            text: "Hide to tray"
            icon.source: "../assets/icons/hide.svg"
            onClicked: header.hideClicked()
        }
    }
}
