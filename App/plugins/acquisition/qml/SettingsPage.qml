import QtQuick
import QtQuick.Layouts
import Yggdrasil.Ui

// Page with the settings of the plugin
ColumnLayout {
    id: page

    required property SourceFinder sources

    signal closed

    spacing: 0

    PageTitle {
        Layout.preferredHeight: 40
        Layout.leftMargin: 4
        text: "Settings"
        onBack: page.closed()
    }

    OptionSwitch {
        Layout.fillWidth: true
        Layout.topMargin: 8
        Layout.leftMargin: 16
        Layout.rightMargin: 16
        text: "Start lost devices again"
        hint: "When a device that you started here comes back, it starts by itself with the same settings."
        checked: page.sources.startLostDevices
        onToggled: page.sources.startLostDevices = checked
    }

    Item {
        Layout.fillHeight: true
    }
}
