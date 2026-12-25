pragma ComponentBehavior: Bound

import QtQuick
import Yggdrasil.Ui

// Name of a source and a form with its settings. Electrodes with known places
// can be chosen on a head.
Item {
    id: details

    // Null when the source disappears
    property Source source: null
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
    readonly property bool headShown: headWanted && headMap.fits

    onSourceChanged: form.contentY = 0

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
            text: details.source ? details.source.kind + ", " + details.source.address : ""
            textFormat: Text.PlainText
            maximumLineCount: 1
            elide: Text.ElideRight
            color: Theme.softText
            font.pixelSize: 15
        }
    }

    ViewSwitch {
        id: views

        anchors.right: parent.right
        anchors.rightMargin: 24
        y: 24
        visible: headMap.fits
        head: details.headWanted
        onClicked: head => details.headWanted = head
    }

    ScrollColumn {
        id: form

        y: 63
        width: details.headShown ? headMap.x : parent.width
        height: parent.height - y

        Column {
            x: 24
            width: details.headShown ? 180 : Math.min(form.width - 48, 720)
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
    }

    HeadMap {
        id: headMap

        x: 216
        y: 38
        width: parent.width - x - 14
        height: parent.height - y - 8
        visible: details.headShown
        setting: details.electrodes
    }
}
