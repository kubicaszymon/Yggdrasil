pragma ComponentBehavior: Bound

import QtQuick

// Electrodes in their places on a head, as big as the space allows
Item {
    id: map

    // Null when the source has no electrodes
    required property Setting setting
    // Bottom left corner of the icons at the top right and top left corner of the
    // button at the bottom right, the head goes around them
    required property point icons
    required property point button

    // Only the options that have a place
    readonly property var electrodes: {
        const places = setting?.places ?? [];
        const all = places.map((place, option) => ({
                    place: place,
                    option: option,
                    name: setting.options[option]
                }));
        return all.filter(electrode => electrode.place);
    }
    readonly property list<bool> chosen: setting?.chosen ?? []

    // Distance between the two closest electrodes, 0 when there are none
    readonly property real nearest: {
        let least = electrodes.length > 0 ? 1 : 0;
        for (let i = 1; i < electrodes.length && least > 0; ++i) {
            for (let j = 0; j < i; ++j) {
                const a = electrodes[i].place;
                const b = electrodes[j].place;
                least = Math.min(least, Math.hypot(a.x - b.x, a.y - b.y));
            }
        }
        return least;
    }

    // The farthest electrodes, counted from the middle
    readonly property real reachSide: farthest(place => Math.abs(place.x))
    readonly property real reachUp: farthest(place => place.y)
    readonly property real reachDown: farthest(place => -place.y)

    // Pixels from the middle to an ear. The biggest head that fits, 0 when the
    // electrodes would be too small for their names.
    readonly property int radius: {
        // More space than 42 pixels for every electrode is not needed
        const biggest = Math.max(210, 42 / nearest);
        for (let r = Math.floor(Math.min(width, biggest)); electrodeSize(r) >= 24; --r) {
            const high = space(r, reachUp, 15) + space(r, reachDown, 2);
            if (2 * space(r, reachSide, 9) <= width && high <= height && !coversCorner(r))
                return r;
        }
        return 0;
    }
    readonly property bool fits: radius > 0

    readonly property point middle: middleOf(radius)

    // Tab goes only to this electrode, the arrows go to the others
    property int current: 0

    function farthest(distance: var): real {
        return electrodes.reduce((most, electrode) => Math.max(most, distance(electrode.place)), 0);
    }

    function electrodeSize(r: int): int {
        return Math.min(36, Math.floor(nearest * r - 2));
    }

    // The outline goes around the electrodes of the ring at 0.8
    function outlineRadius(r: int): real {
        return 0.8 * r + electrodeSize(r) / 2 + 5;
    }

    // Space in one direction: for the outline with its nose or ear, or for an
    // electrode that is behind the outline
    function space(r: int, reach: real, margin: int): real {
        return Math.max(outlineRadius(r) + margin, reach * r + electrodeSize(r) / 2);
    }

    function middleOf(r: int): point {
        const y = (height + space(r, reachUp, 15) - space(r, reachDown, 2)) / 2;
        return Qt.point(Math.round(width / 2), Math.round(y));
    }

    // True when the outline or an electrode is less than 8 pixels from the icons
    // or from the button
    function coversCorner(r: int): bool {
        const middle = middleOf(r);
        const covers = (x, y, size) => {
            const toIcons = Math.hypot(Math.max(0, icons.x - x), Math.max(0, y - icons.y));
            const toButton = Math.hypot(Math.max(0, button.x - x), Math.max(0, button.y - y));
            return Math.min(toIcons, toButton) < size + 8;
        };
        if (covers(middle.x, middle.y, outlineRadius(r)))
            return true;
        return electrodes.some(electrode => covers(middle.x + electrode.place.x * r, middle.y - electrode.place.y * r, electrodeSize(r) / 2));
    }

    // To the closest electrode in this direction, at most 45 degrees to the side
    function move(right: int, up: int) {
        const from = electrodes[current].place;
        let closest = -1;
        let least = Infinity;
        electrodes.forEach((electrode, index) => {
            const x = electrode.place.x - from.x;
            const y = electrode.place.y - from.y;
            const ahead = x * right + y * up;
            const aside = Math.abs(x * up - y * right);
            if (ahead > 0 && aside <= ahead && Math.hypot(x, y) < least) {
                closest = index;
                least = Math.hypot(x, y);
            }
        });
        buttons.itemAt(closest)?.forceActiveFocus(Qt.TabFocusReason);
    }

    // Another device has other electrodes
    onElectrodesChanged: current = 0

    Keys.onLeftPressed: move(-1, 0)
    Keys.onRightPressed: move(1, 0)
    Keys.onUpPressed: move(0, 1)
    Keys.onDownPressed: move(0, -1)

    HeadOutline {
        x: map.middle.x - radius
        y: map.middle.y - radius
        width: 2 * map.outlineRadius(map.radius)
        innerRadius: 0.8 * map.radius
        visible: map.fits
    }

    Repeater {
        id: buttons

        model: map.fits ? map.electrodes : []

        Electrode {
            required property int index
            required property var modelData

            // Whole pixels keep the letters sharp
            x: Math.round(map.middle.x + modelData.place.x * map.radius - radius)
            y: Math.round(map.middle.y - modelData.place.y * map.radius - radius)
            width: map.electrodeSize(map.radius)
            text: modelData.name
            // Undefined only while the source changes
            chosen: map.chosen[modelData.option] ?? false
            focusPolicy: activeFocus || index === map.current ? Qt.StrongFocus : Qt.ClickFocus
            onClicked: map.setting.click(modelData.option)
            onActiveFocusChanged: {
                if (activeFocus)
                    map.current = index;
            }
        }
    }
}
