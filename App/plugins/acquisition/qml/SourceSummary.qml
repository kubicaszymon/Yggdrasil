import QtQuick
import Yggdrasil.Ui

// What a device does after Start, and with what settings
Column {
    id: summary

    // Null when no device works
    required property Source source

    topPadding: 19
    spacing: 17

    ValueRow {
        width: parent.width
        name: summary.source?.stateName ?? ""
    }

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.divider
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
