import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Window of the test device, X ends the program
Window {
    id: window

    // The window always fits its content
    readonly property int contentHeight: page.implicitHeight + 32

    width: 380
    minimumWidth: 380
    maximumWidth: 380
    height: contentHeight
    minimumHeight: contentHeight
    maximumHeight: contentHeight
    visible: true
    title: agent.name
    color: Theme.background

    Agent {
        id: agent
    }

    ColumnLayout {
        id: page

        x: 20
        y: 14
        width: window.width - 40
        spacing: 0

        Text {
            text: agent.deviceName
            color: Theme.text
            font.pixelSize: 24
            font.bold: true
        }

        Text {
            text: "EEG, artificial signal"
            color: Theme.softText
            font.pixelSize: 15
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: 10
            Layout.bottomMargin: 14
            implicitHeight: 1
            color: Theme.divider
        }

        Text {
            visible: agent.error !== ""
            text: agent.error
            color: Theme.warning
        }

        RowLayout {
            visible: agent.error === ""

            Text {
                Layout.alignment: Qt.AlignTop
                text: "Address"
                color: Theme.text
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 9

                Repeater {
                    model: agent.addresses

                    delegate: RowLayout {
                        id: line

                        required property var modelData

                        spacing: 0

                        Text {
                            Layout.fillWidth: true
                            text: line.modelData.card
                            color: Theme.softText
                            horizontalAlignment: Text.AlignRight
                            elide: Text.ElideRight
                        }

                        Text {
                            Layout.preferredWidth: 112
                            text: line.modelData.address
                            color: Theme.text
                            font.bold: true
                            horizontalAlignment: Text.AlignRight
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: agent.addresses.length === 0
                    text: "No network"
                    color: Theme.softText
                    horizontalAlignment: Text.AlignRight
                }
            }
        }

        RowLayout {
            Layout.topMargin: 17
            visible: agent.error === ""

            Text {
                text: "Port"
                color: Theme.text
            }

            Text {
                Layout.fillWidth: true
                text: agent.port
                color: Theme.text
                font.bold: true
                horizontalAlignment: Text.AlignRight
            }
        }

        RowLayout {
            Layout.topMargin: 17
            visible: agent.error === ""

            Text {
                Layout.alignment: Qt.AlignTop
                text: "Connected"
                color: Theme.text
            }

            Text {
                readonly property bool nobody: agent.clients.length === 0

                Layout.fillWidth: true
                text: nobody ? "Nobody" : agent.clients.join("\n")
                color: nobody ? Theme.softText : Theme.text
                font.bold: !nobody
                horizontalAlignment: Text.AlignRight
                lineHeight: 26
                lineHeightMode: Text.FixedHeight
            }
        }
    }
}
