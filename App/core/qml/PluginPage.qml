import QtQuick
import QtQuick.Layouts

// Settings of one plugin
ColumnLayout {
    id: page

    required property PluginOptions options

    spacing: 0

    OptionSwitch {
        Layout.fillWidth: true
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        Layout.topMargin: 8
        text: "Restart after a crash"
        hint: "When off, the plugin waits for you to start it."
        checked: page.options.restartCrashed
        onToggled: page.options.restartCrashed = checked
    }

    RowLayout {
        visible: page.options.restartCrashed
        Layout.fillWidth: true
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        Layout.topMargin: 10

        Text {
            Layout.fillWidth: true
            text: "Restarts in a row"
            color: Theme.text
        }

        NumberField {
            number: page.options.maxRestarts
            placeholderText: "no limit"
            onEntered: number => page.options.maxRestarts = number
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: 20
        Layout.bottomMargin: 18
        implicitHeight: 1
        color: Theme.divider
    }

    OptionSwitch {
        Layout.fillWidth: true
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        text: "Restart when it does not respond"
        hint: "Data that the plugin has not saved is lost."
        checked: page.options.restartSilent
        onToggled: page.options.restartSilent = checked
    }

    RowLayout {
        visible: page.options.restartSilent
        Layout.fillWidth: true
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        Layout.topMargin: 10

        Text {
            Layout.fillWidth: true
            text: "Seconds without response"
            color: Theme.text
        }

        NumberField {
            number: page.options.maxSilence
            onEntered: number => page.options.maxSilence = number
        }
    }

    Item {
        Layout.fillHeight: true
        Layout.minimumHeight: 24
    }
}
