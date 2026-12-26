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
            text: agent.device.name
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

        ValueRow {
            Layout.fillWidth: true
            Layout.topMargin: 17
            visible: agent.error === ""
            name: "Port"
            value: agent.port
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

        // What the device does, with the settings of the last Start
        ColumnLayout {
            Layout.topMargin: 8
            visible: agent.error === ""
            spacing: 17

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Theme.divider
            }

            ValueRow {
                Layout.fillWidth: true
                name: "State"
                // "ready" is shown as "Ready"
                value: agent.device.state.charAt(0).toUpperCase() + agent.device.state.slice(1)
            }

            ValueRow {
                Layout.fillWidth: true
                name: "Sampling rate"
                value: agent.device.rate + " Hz"
            }

            ValueRow {
                Layout.fillWidth: true
                name: "Channels"
                value: agent.device.channels.length + " of " + agent.device.allChannels.length
                details: agent.device.channels
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Theme.divider
            }

            // Switches that imitate a failure
            OptionSwitch {
                Layout.fillWidth: true
                text: "Wi-Fi lost"
                hint: "Works on, sends the data later"
                onToggled: agent.setWifiLost(checked)
            }

            OptionSwitch {
                Layout.fillWidth: true
                text: "Weak Wi-Fi"
                hint: "Short breaks all the time"
                onToggled: agent.setWeakWifi(checked)
            }
        }
    }
}
