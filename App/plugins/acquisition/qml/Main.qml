import QtQuick
import Yggdrasil.Ui

// Main window of Acquisition: the list and next to it the settings, which can
// also have their own window. X only hides everything, the plugin works on.
Window {
    id: window

    required property SourceFinder sources
    required property Shutdown shutdown
    // The core has started the plugin again after a crash
    required property bool restarted
    // Null again when the source disappears
    property Source chosen: null
    property bool noteShown: false
    readonly property int listWidth: 300

    width: 900
    height: 452
    minimumWidth: 620
    minimumHeight: 300
    title: "Acquisition"
    color: Theme.background
    contentItem.enabled: !shutdown.running

    // Leaves only the list
    function shrink() {
        minimumWidth = listWidth;
        width = listWidth;
    }

    // The same x, or less when the window would not fit on the screen
    function fitted(x: int, width: int): int {
        const left = bar.Screen.virtualX;
        return Math.max(left, Math.min(x, left + bar.Screen.width - width));
    }

    // Puts the window with the settings next to the list
    function placeSettings(width: int) {
        settings.setGeometry(fitted(x + listWidth + 16, width), y, width, height);
        settings.placed = true;
    }

    function splitWindow() {
        placeSettings(rightSide.width);
        layout.split = true;
        shrink();
    }

    // The settings keep their size
    function joinWindows() {
        const joined = listWidth + settings.width;
        layout.split = false;
        setGeometry(fitted(x, joined), y, joined, settings.height);
        // Last, because it resizes the window too
        minimumWidth = 620;
    }

    onVisibleChanged: layout.hidden = !visible
    onClosing: close => {
        close.accepted = false;
        hide();
        if (!noteShown)
            tray.showMessage("Acquisition is still running", "Click its icon next to the clock to show the window. To end it, click Stop in Yggdrasil.");
        noteShown = true;
    }

    // The first search starts by itself, before anything is shown
    Component.onCompleted: {
        if (layout.split)
            shrink();
        sources.search();
        // After a crash the window stays hidden when it was hidden
        visible = !(restarted && layout.hidden);
    }

    Tray {
        id: tray

        alert: window.sources.alert
        onClicked: showWindow(window)
    }

    WindowLayout {
        id: layout
    }

    // It belongs to the main window, so Windows keeps it in front of the list and
    // minimizes both together
    Window {
        id: settings

        // False after a start, until it opens next to the list
        property bool placed: false

        transientParent: window
        // No button that would minimize it alone
        flags: Qt.Window | Qt.WindowTitleHint | Qt.WindowSystemMenuHint | Qt.WindowMaximizeButtonHint | Qt.WindowCloseButtonHint
        minimumWidth: 320
        minimumHeight: 300
        visible: layout.split && window.visible && window.chosen !== null
        title: window.chosen?.name ?? ""
        color: Theme.background
        contentItem.enabled: !window.shutdown.running

        onVisibleChanged: {
            if (visible && !placed)
                window.placeSettings(600);
            // The keyboard would stay in the hidden window
            if (!visible && active)
                window.requestActivate();
        }
        onClosing: close => {
            close.accepted = false;
            window.chosen = null;
        }
    }

    ShutdownWindow {
        shutdown: window.shutdown
        x: bar.Screen.virtualX + (bar.Screen.width - width) / 2
        y: bar.Screen.virtualY + (bar.Screen.height - height) / 2
    }

    SourceBar {
        id: bar

        // One pixel is for the divider
        width: layout.split ? parent.width : window.listWidth - 1
        height: parent.height
        alone: layout.split
        sources: window.sources
        chosen: window.chosen
        onSourceClicked: source => window.chosen = source
    }

    Rectangle {
        id: divider

        anchors.left: bar.right
        width: 1
        height: parent.height
        visible: !layout.split
        color: Theme.divider
    }

    // Right side
    Item {
        id: rightSide

        anchors.left: divider.right
        anchors.right: parent.right
        height: parent.height
        visible: !layout.split

        // Goes to the other window as it is, so nothing in it is lost
        SourceDetails {
            parent: layout.split ? settings.contentItem : rightSide
            anchors.fill: parent
            visible: window.chosen !== null
            source: window.chosen
            ownWindow: layout.split
            onMoveClicked: {
                // Maximized windows need their normal sizes first
                if (layout.split)
                    settings.showNormal();
                window.showNormal();
                Qt.callLater(layout.split ? window.joinWindows : window.splitWindow);
            }
        }

        Column {
            anchors.centerIn: parent
            spacing: 10
            visible: window.chosen === null

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: bar.nothingFound
                text: "No devices found"
                color: Theme.text
                font.pixelSize: 20
                font.bold: true
            }

            Text {
                width: 270
                text: {
                    if (bar.nothingFound)
                        return bar.advice;
                    return bar.empty ? "" : "Choose a source on the left.";
                }
                wrapMode: Text.Wrap
                lineHeight: 1.35
                horizontalAlignment: Text.AlignHCenter
                color: Theme.softText
                font.pixelSize: 15
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                topPadding: 6
                spacing: 8
                visible: bar.nothingFound

                TextButton {
                    text: "Refresh"
                    onClicked: window.sources.search()
                }

                TextButton {
                    text: "Add address"
                    enabled: bar.page !== SourceBar.Address
                    onClicked: bar.page = SourceBar.Address
                }
            }
        }
    }
}
