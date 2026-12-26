import QtQuick
import Yggdrasil.Ui

// What a source does when its settings cannot be changed, and what they are
Column {
    id: summary

    // Null when the settings can be changed
    required property Source source
    // An LSL stream has no settings, only the rate and the channels
    readonly property bool hasAgent: source?.hasAgent ?? true
    readonly property bool lost: source?.lost ?? false
    readonly property bool changed: (source?.warning ?? "") !== ""

    topPadding: 19
    spacing: 17

    // The values below show what has changed, until the user has clicked OK
    Rectangle {
        width: parent.width
        height: Math.max(60, warningTexts.height + 24)
        visible: summary.changed
        radius: 4
        color: "transparent"
        border.color: Theme.warning

        Column {
            id: warningTexts

            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.right: okButton.left
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Text {
                width: parent.width
                text: summary.source?.warning ?? ""
                wrapMode: Text.Wrap
                color: Theme.warning
                font.bold: true
            }

            Text {
                width: parent.width
                visible: text !== ""
                text: summary.source?.warningHint ?? ""
                wrapMode: Text.Wrap
                color: Theme.softText
                font.pixelSize: 15
            }
        }

        TextButton {
            id: okButton

            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: "OK"
            onClicked: summary.source.acceptSettings()
        }
    }

    Column {
        width: parent.width
        spacing: 11

        ValueRow {
            width: parent.width
            name: {
                if (summary.source?.noData)
                    return "No data for";
                if (summary.lost)
                    return "Lost for";
                return value === "" ? summary.source?.stateName ?? "" : "Streaming for";
            }
            value: (summary.lost ? summary.source.lostTime : summary.source?.streamingTime) ?? ""
            warning: summary.lost
        }

        Text {
            width: parent.width
            visible: summary.lost
            text: summary.source?.lostHint ?? ""
            wrapMode: Text.Wrap
            color: Theme.softText
            font.pixelSize: 15
        }
    }

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.divider
    }

    ValueRow {
        width: parent.width
        visible: !summary.hasAgent
        name: "Sampling rate"
        value: summary.source?.rate ?? ""
        oldValue: summary.source?.oldRate ?? ""
    }

    ValueRow {
        width: parent.width
        visible: !summary.hasAgent
        name: "Channels"
        value: summary.source?.channelCount ?? ""
        oldValue: summary.source?.oldChannelCount ?? ""
        details: summary.source?.channelNames ?? []
        oldDetails: summary.source?.oldChannelNames ?? []
    }

    Repeater {
        model: summary.source?.settings ?? []

        ValueRow {
            required property Setting modelData
            readonly property var chosen: namesOf(modelData.chosen)
            readonly property var expected: summary.changed ? namesOf(modelData.expected) : chosen

            function namesOf(chosen: list<bool>): list<string> {
                return modelData.options.filter((name, option) => chosen[option]);
            }

            function textOf(names: list<string>): string {
                if (modelData.many)
                    return names.length + " of " + modelData.options.length;
                if (names.length === 0 || modelData.unit === "")
                    return names.join();
                return names[0] + " " + modelData.unit;
            }

            width: parent.width
            name: modelData.name
            value: textOf(chosen)
            oldValue: textOf(expected)
            details: modelData.many ? chosen : []
            oldDetails: modelData.many ? expected : []
        }
    }
}
