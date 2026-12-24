pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Page for a device that has to be asked by its address
ColumnLayout {
    id: page

    required property SourceFinder sources
    // The address in the field was asked and has not changed since then
    property bool asked: false
    readonly property bool noAnswer: asked && !sources.searching
    // Copying can add spaces, and the numeric keypad can give commas
    readonly property string address: field.text.trim().replace(/,/g, ".")

    signal closed
    signal connected(source: Source)

    function ask(address: string) {
        field.text = address;
        field.forceActiveFocus();
        sources.connectTo(address);
        asked = true;
    }

    spacing: 0

    Component.onCompleted: field.forceActiveFocus()

    Connections {
        target: page.sources

        function onConnectedTo(source: Source) {
            // A late answer must not disturb somebody who types again
            if (page.asked)
                page.connected(source);
        }
    }

    Shortcut {
        sequence: "Esc"
        onActivated: page.closed()
    }

    RowLayout {
        Layout.preferredHeight: 40
        Layout.leftMargin: 4
        spacing: 2

        SmallIconButton {
            text: "Back"
            icon.source: "../assets/icons/back.svg"
            onClicked: page.closed()
        }

        Text {
            text: "Add address"
            color: Theme.softText
            font.pixelSize: 15
        }
    }

    RowLayout {
        Layout.topMargin: 6
        Layout.leftMargin: 16
        Layout.rightMargin: 16
        spacing: 8

        InputField {
            id: field

            Layout.fillWidth: true
            warning: page.noAnswer
            readOnly: page.asked && page.sources.searching
            validator: RegularExpressionValidator {
                regularExpression: /[0-9.,\s]*/
            }
            onTextEdited: page.asked = false
            onAccepted: {
                if (connectButton.enabled)
                    page.ask(page.address);
            }
        }

        TextButton {
            id: connectButton

            readonly property bool waiting: page.sources.searching

            Layout.preferredWidth: 98
            text: waiting ? "Searching" : "Connect"
            enabled: !waiting && page.sources.isAddress(page.address)
            // The text must be easy to read also during the search
            opacity: enabled ? 1 : (waiting ? 0.6 : 0.3)
            onClicked: page.ask(page.address)
        }
    }

    Text {
        Layout.fillWidth: true
        Layout.topMargin: 10
        Layout.leftMargin: 16
        Layout.rightMargin: 16
        text: {
            if (page.noAnswer)
                return "<font color='" + Theme.warning + "'>No answer.</font> Check the address and that the device is on.";
            return "For a device that Refresh does not find, for example in another network.";
        }
        textFormat: Text.StyledText
        wrapMode: Text.Wrap
        lineHeight: 20
        lineHeightMode: Text.FixedHeight
        color: Theme.softText
        font.pixelSize: 15
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: 10
        visible: added.count > 0
        implicitHeight: 1
        color: Theme.divider
    }

    Text {
        Layout.topMargin: 15
        Layout.bottomMargin: 5
        Layout.leftMargin: 16
        visible: added.count > 0
        text: "Refresh also checks these addresses"
        color: Theme.softText
        font.pixelSize: 15
    }

    ScrollColumn {
        id: rows

        Layout.fillWidth: true
        Layout.fillHeight: true

        Repeater {
            id: added

            model: page.sources.addedAddresses

            delegate: Item {
                id: row

                required property string modelData

                width: rows.width
                height: 50

                ListRow {
                    anchors.fill: parent
                    text: row.modelData
                    enabled: !page.sources.searching
                    onClicked: page.ask(text)
                }

                Column {
                    x: 16
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 4

                    Text {
                        text: row.modelData
                        color: Theme.text
                        font.bold: true
                    }

                    Text {
                        text: page.sources.connectedAddresses.includes(row.modelData) ? "Connected" : "Not connected"
                        color: Theme.softText
                        font.pixelSize: 15
                    }
                }

                SmallIconButton {
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Remove"
                    icon.source: "../assets/icons/remove.svg"
                    onClicked: page.sources.removeAddress(row.modelData)
                }
            }
        }
    }
}
