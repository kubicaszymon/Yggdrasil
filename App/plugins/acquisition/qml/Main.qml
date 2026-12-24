import QtQuick
import Yggdrasil.Ui

// Main window of Acquisition. X only hides it, the plugin works on.
Window {
    id: window

    property bool noteShown: false

    width: 900
    height: 452
    visible: true
    title: "Acquisition"
    color: Theme.background

    onClosing: close => {
        close.accepted = false;
        hide();
        if (!noteShown)
            tray.showMessage("Acquisition is still running", "Click its icon next to the clock to show the window. To end it, click Stop in Yggdrasil.");
        noteShown = true;
    }

    Tray {
        id: tray

        onClicked: showWindow(window)
    }
}
