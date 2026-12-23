import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts

// Settings of the core
ColumnLayout {
    id: page

    required property PluginList plugins
    // True when the question "Quit Yggdrasil?" is shown
    property bool asking: false

    spacing: 0

    // The question must not wait here when the page is opened again
    onVisibleChanged: asking = false

    FolderDialog {
        id: folderDialog

        onAccepted: page.plugins.folderUrl = selectedFolder
    }

    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        implicitHeight: options.y + options.implicitHeight + 35
        clip: true

        ColumnLayout {
            id: options

            x: 20
            y: 11
            width: parent.width - 40
            spacing: 18

            ColumnLayout {
                spacing: 9

                Text {
                    text: "Plugin folder"
                    color: Theme.text
                    font.bold: true
                }

                RowLayout {
                    spacing: 8

                    TextField {
                        id: folderField

                        Layout.fillWidth: true
                        implicitHeight: 44
                        leftPadding: 10
                        rightPadding: 10
                        text: page.plugins.folder
                        color: Theme.text
                        onEditingFinished: page.plugins.folder = text

                        background: Rectangle {
                            radius: 4
                            color: Theme.field
                            border.width: folderField.activeFocus ? 3 : 1
                            border.color: folderField.activeFocus ? "white" : Theme.border
                        }
                    }

                    TextButton {
                        implicitHeight: 44
                        text: "Browse"
                        onClicked: {
                            folderDialog.currentFolder = page.plugins.folderUrl;
                            folderDialog.open();
                        }
                    }
                }
            }

            RowLayout {
                spacing: 8

                Column {
                    Layout.fillWidth: true
                    spacing: 5

                    Text {
                        text: "Plugin list"
                        color: Theme.text
                        font.bold: true
                    }

                    Text {
                        text: {
                            if (turn.running)
                                return "Reading the folder";
                            return page.plugins.count === 1 ? "1 plugin found" : page.plugins.count + " plugins found";
                        }
                        color: Theme.softText
                        font.pixelSize: 15
                    }
                }

                TextButton {
                    implicitHeight: 44
                    leftPadding: 36
                    text: "Refresh"
                    onClicked: {
                        page.plugins.refresh();
                        turn.start();
                    }

                    Image {
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        source: "../assets/icons/refresh.svg"
                        sourceSize: Qt.size(20, 20)

                        // Reading is too quick to be seen, so the arrow turns once
                        RotationAnimation on rotation {
                            id: turn

                            running: false
                            from: 0
                            to: 360
                            duration: 800
                            easing.type: Easing.InOutQuad
                        }
                    }
                }
            }
        }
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
