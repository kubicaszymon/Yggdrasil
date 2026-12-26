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

    topPadding: 19
    spacing: 17

    Column {
        width: parent.width
        spacing: 11

        ValueRow {
            width: parent.width
            name: {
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
            text: "It will be connected again when it comes back."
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
    }

    ValueRow {
        width: parent.width
        visible: !summary.hasAgent
        name: "Channels"
        value: summary.source?.channelCount ?? ""
        details: summary.source?.channelNames ?? []
    }

    Repeater {
        model: summary.source?.settings ?? []

        ValueRow {
            required property Setting modelData
            readonly property var chosen: {
                const chosen = modelData.chosen;
                return modelData.options.filter((name, option) => chosen[option]);
            }

            width: parent.width
            name: modelData.name
            value: {
                if (modelData.many)
                    return chosen.length + " of " + modelData.options.length;
                if (chosen.length === 0 || modelData.unit === "")
                    return chosen.join();
                return chosen[0] + " " + modelData.unit;
            }
            details: modelData.many ? chosen : []
        }
    }
}
