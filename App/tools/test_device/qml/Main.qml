import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Window of the test device, X ends the program
Window {
    id: window

    // The window always fits its content
    readonly property int contentWidth: page.implicitWidth + 40
    readonly property int contentHeight: page.implicitHeight + 32

    width: contentWidth
    minimumWidth: contentWidth
    maximumWidth: contentWidth
    height: contentHeight
    minimumHeight: contentHeight
    maximumHeight: contentHeight
    visible: true
    title: agent.name
    color: Theme.background

    Agent {
        id: agent
    }

    RowLayout {
        id: page

        x: 20
        y: 14
        spacing: 20

        ColumnLayout {
            Layout.preferredWidth: 340
            Layout.alignment: Qt.AlignTop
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
                    value: {
                        if (battery.checked)
                            return "Off";
                        // "ready" is shown as "Ready"
                        return agent.device.state.charAt(0).toUpperCase() + agent.device.state.slice(1);
                    }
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
            }
        }

        Rectangle {
            Layout.fillHeight: true
            visible: agent.error === ""
            implicitWidth: 1
            color: Theme.divider
        }

        // Switches that imitate a failure
        ColumnLayout {
            Layout.preferredWidth: 320
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: 6
            visible: agent.error === ""
            spacing: 17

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

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: Theme.divider
            }

            OptionSwitch {
                id: battery

                Layout.fillWidth: true
                text: "Battery removed"
                hint: "The device starts anew when it is back"
                onToggled: agent.setBatteryRemoved(checked)
            }

            OptionSwitch {
                Layout.fillWidth: true
                text: "Amplifier unplugged"
                hint: "Answers, but has no hardware"
                onToggled: agent.device.setUnplugged(checked)
            }

            OptionSwitch {
                Layout.fillWidth: true
                text: "No samples"
                hint: "The stream exists, but it is silent"
                onToggled: agent.device.setSilent(checked)
            }

            OptionSwitch {
                Layout.fillWidth: true
                text: "Other electrodes"
                hint: "And another rate, from the next start"
                onToggled: agent.device.setOtherElectrodes(checked)
            }

            OptionSwitch {
                Layout.fillWidth: true
                text: "Refuse to start"
                hint: "Answers with an error"
                onToggled: agent.device.setRefusing(checked)
            }
        }
    }
}
