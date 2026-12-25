pragma ComponentBehavior: Bound

import QtQuick
import Yggdrasil.Ui

// Name of a source and a form with its settings. Electrodes with known places
// can be chosen on a head. After Start there is only text.
Item {
    id: details

    // Null when the source disappears
    property Source source: null
    readonly property bool working: source?.working ?? false
    readonly property bool refused: (source?.refusal ?? "") !== ""
    // The first setting with electrodes, null when there is none
    readonly property Setting electrodes: {
        for (const setting of source?.settings ?? []) {
            if (setting.places.some(place => place))
                return setting;
        }
        return null;
    }

    // The user can prefer tiles, for all sources
    property bool headWanted: true
    readonly property bool headShown: headWanted && headMap.fits && !working

    onSourceChanged: form.contentY = 0
    onWorkingChanged: form.contentY = 0

    Column {
        x: 24
        y: 15
        width: (views.visible ? views.x - 16 : parent.width - 24) - x
        spacing: 6

        Text {
            width: parent.width
            text: details.source?.name ?? ""
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 24
            font.bold: true
        }

        Text {
            width: parent.width
            text: {
                if (details.refused)
                    return details.source.refusal;
                return details.source ? details.source.kind + ", " + details.source.address : "";
            }
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            color: details.refused ? Theme.warning : Theme.softText
            font.pixelSize: 15
        }
    }

    ViewSwitch {
        id: views

        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        visible: headMap.fits && !details.working
        head: details.headWanted
        onClicked: head => details.headWanted = head
    }

    ScrollColumn {
        id: form

        y: 63
        width: details.headShown ? headMap.x : parent.width
        // Start is under the form, but next to the column of the head
        height: parent.height - y - (details.headShown ? 22 : 70)

        Column {
            x: 24
            width: details.headShown ? 180 : Math.min(form.width - 48, 720)
            visible: !details.working
            topPadding: 16
            spacing: 18

            Repeater {
                model: details.source?.settings ?? []

                SettingSection {
                    required property Setting modelData

                    width: parent.width
                    setting: modelData
                    narrow: details.headShown
                    onHead: details.headShown && modelData === details.electrodes
                }
            }
        }

        SourceSummary {
            x: 24
            width: Math.min(form.width - 48, 720)
            visible: details.working
            // Before Start it would only follow every click in the form
            source: details.working ? details.source : null
        }
    }

    HeadMap {
        id: headMap

        x: 216
        y: 38
        width: parent.width - x - 14
        height: parent.height - y - 8
        visible: details.headShown
        setting: details.electrodes
        button: Qt.point(buttons.x - x, buttons.y - y)
    }

    StartStop {
        id: buttons

        anchors.right: parent.right
        anchors.rightMargin: 24
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 22
        width: Math.min(implicitWidth, parent.width - 48)
        source: details.source
    }
}
