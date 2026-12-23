import QtQuick

// Window in the bottom right corner, just above the taskbar
Window {
    id: window

    property bool open: false
    property bool settingsOpen: false
    readonly property int pageHeight: header.height + (settingsOpen ? settings.implicitHeight : tree.implicitHeight)

    function showPanel(): void {
        settingsOpen = false;
        open = true;
        slide(pageHeight);
        raise();
        requestActivate();
    }

    function hidePanel(): void {
        open = false;
        slide(0);
    }

    // Only the panel is animated. The window grows before it and shrinks after
    // it, because changing the size of a window in every frame makes it flicker.
    function slide(height: int): void {
        place(Math.max(panel.height, height));
        visible = true;
        animation.to = height;
        animation.restart();
    }

    // Puts the window in the corner, 12 px from the edge of the screen
    function place(height: int): void {
        const area = tray.freeArea;
        setGeometry(area.x + area.width - width - 12, area.y + area.height - height, width, height);
    }

    width: 400
    title: "Yggdrasil"
    color: "transparent"
    flags: Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint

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

    Tray {
        id: tray

        onClicked: window.open ? window.hidePanel() : window.showPanel()
        onFreeAreaChanged: window.place(window.height)
    }

    NumberAnimation {
        id: animation

        target: panel
        property: "height"
        duration: 350
        easing.type: Easing.Bezier
        easing.bezierCurve: [0.3, 0, 0.2, 1, 1, 1]
        onFinished: {
            if (window.open)
                window.place(panel.height);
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
            anchors.bottom: parent.bottom
            width: parent.width
        }

        SettingsPage {
            id: settings

            visible: window.settingsOpen
            anchors.bottom: parent.bottom
            width: parent.width
        }
    }
}
