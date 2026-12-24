pragma ComponentBehavior: Bound

import QtQuick
import Yggdrasil.Ui

// Window in the bottom right corner, just above the taskbar
Window {
    id: window

    required property PluginList pluginList
    required property PluginServer server
    property bool open: false
    property bool quitting: false
    // What is shown under the header: tree, settings or pluginPage
    property Item page: tree
    // After Quit the program waits until all plugins are closed
    readonly property bool finished: quitting && pluginList.aliveCount === 0
    readonly property int pageHeight: fit(page.implicitHeight)

    // Adds the header, the panel cannot be higher than the screen
    function fit(height: int): int {
        return Math.min(header.height + height, mainScreen.freeArea.height - 12);
    }

    function showPanel(): void {
        page = tree;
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
            page = tree;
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
        const area = mainScreen.freeArea;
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

    // Yggdrasil was started once more
    Connections {
        target: window.server

        function onShowRequested(): void {
            window.showPanel();
        }
    }

    MainScreen {
        id: mainScreen

        onFreeAreaChanged: window.place()
    }

    Tray {
        alert: window.pluginList.trouble
        onClicked: window.open ? window.hidePanel() : window.showPanel()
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
            title: {
                if (window.page === pluginPage)
                    return pluginPage.plugin.name;
                return window.page === settings ? "Settings" : "Yggdrasil";
            }
            mainPage: window.page === tree
            onBackClicked: window.page = tree
            onSettingsClicked: window.page = settings
            onHideClicked: window.hidePanel()
        }

        PluginTree {
            id: tree

            // Without the port no plugin can connect
            readonly property bool portFree: window.server.error === ""

            visible: window.page === tree
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            width: parent.width
            plugins: portFree ? window.pluginList.plugins : []
            emptyTitle: portFree ? "No plugins in this folder:" : window.server.error
            emptyText: portFree ? window.pluginList.folder : "Choose another port in settings, then quit Yggdrasil and start it again."
            startAllowed: !window.quitting
            onSettingsClicked: plugin => {
                pluginPage.plugin = plugin;
                window.page = pluginPage;
            }
        }

        SettingsPage {
            id: settings

            visible: window.page === settings
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            width: parent.width
            aliveCount: window.pluginList.aliveCount
            onQuitClicked: window.quit()
        }

        // Created again for every plugin
        Loader {
            id: pluginPage

            property Plugin plugin: null

            active: window.page === pluginPage
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            width: parent.width
            sourceComponent: PluginPage {
                options: pluginPage.plugin.options
            }
        }
    }
}
