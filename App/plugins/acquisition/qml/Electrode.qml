import QtQuick

// One electrode on the head, a round option
OptionButton {
    id: electrode

    // Only the circle can be clicked, because its corners can cover a neighbour
    containmentMask: QtObject {
        function contains(point: point): bool {
            return Math.hypot(point.x - electrode.radius, point.y - electrode.radius) <= electrode.radius;
        }
    }

    height: width
    tile: true
    radius: width / 2
    // Two lines are farther from the middle, where the circle is narrower
    horizontalPadding: (text.includes("/") ? 0.12 : 0.09) * width
    font.pixelSize: Math.min(15, 0.47 * width)

    contentItem: Text {
        // The slash means "or", so a name can be broken there
        text: electrode.text.replace("/", "/\n")
        textFormat: Text.PlainText
        font: electrode.font
        // A long name gets smaller letters, and is cut only when it still does
        // not fit
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 8
        wrapMode: Text.WrapAnywhere
        maximumLineCount: 2
        elide: Text.ElideRight
        color: electrode.textColor
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
