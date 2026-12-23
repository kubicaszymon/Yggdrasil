import QtQuick

// Window in the bottom right corner, just above the taskbar
Window {
    id: window

    property bool open: false
    property bool settingsOpen: false
    property bool quitting: false
    // After Quit the program waits until all plugins are closed
    readonly property bool finished: quitting && pluginList.aliveCount === 0
    readonly property int pageHeight: fit(settingsOpen ? settings.implicitHeight : tree.implicitHeight)

    // Adds the header, the panel cannot be higher than the screen
    function fit(height: int): int {
        return Math.min(header.height + height, tray.freeArea.height - 12);
    }

    function showPanel(): void {
        settingsOpen = false;
        tree.asked = null;
        open = true;
        slide(pageHeight);
        raise();
        requestActivate();
    }

    function hidePanel(): void {
        open = false;
        slide(0);
    }

    function quit(): void {
        quitting = true;
        pluginList.stopAll();
        // The tree shows which plugins are not closed yet
        if (!finished)
            settingsOpen = false;
    }

    // Only the panel moves. The window keeps its size, because its content
    // jumps for a moment when the size changes.
    function slide(height: int): void {
        animation.to = height;
        place();
        visible = true;
        animation.restart();
    }

    // Puts the window above the taskbar, 12 px from the edge of the screen
    function place(): void {
        const area = tray.freeArea;
        setGeometry(area.x + area.width - width - 12, area.y, width, area.height);
        // The window is empty above the panel and does not take clicks there
        const height = Math.max(panel.height, animation.to);
        WindowMask.set(window, Qt.rect(0, area.height - height, width, height));
    }

    width: 400
    title: "Yggdrasil"
    color: "transparent"
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint

    // Qt.quit() would first ask the window, and the window only hides
    onFinishedChanged: Qt.exit(0)

    onPageHeightChanged: {
        if (open)
            slide(pageHeight);
    }

    // Alt+F4 hides the window like the arrow does
    onClosing: close => {
        close.accepted = false;
        hidePanel();
    }

    Component.onCompleted: showPanel()

    PluginList {
        id: pluginList
    }

    Tray {
        id: tray

        onClicked: window.open ? window.hidePanel() : window.showPanel()
        onFreeAreaChanged: window.place()
    }

    GrowAnimation {
        id: animation

        target: panel
        property: "height"
        onFinished: {
            if (window.open)
                window.place();
            else
                window.visible = false;
        }
    }

    Rectangle {
        id: panel

        anchors.bottom: parent.bottom
        width: parent.width
        clip: true
        color: Theme.background
        topLeftRadius: 8
        topRightRadius: 8

        PageHeader {
            id: header

            width: parent.width
            title: window.settingsOpen ? "Settings" : "Yggdrasil"
            mainPage: !window.settingsOpen
            onBackClicked: window.settingsOpen = false
            onSettingsClicked: window.settingsOpen = true
            onHideClicked: window.hidePanel()
        }

        PluginTree {
            id: tree

            visible: !window.settingsOpen
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            width: parent.width
            plugins: pluginList.plugins
            folder: pluginList.folder
            startAllowed: !window.quitting
        }

        SettingsPage {
            id: settings

            visible: window.settingsOpen
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            width: parent.width
            aliveCount: pluginList.aliveCount
            onQuitClicked: window.quit()
        }
    }
}
