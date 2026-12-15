import QtQuick
import QtQuick.Shapes

Item {
    id: icon
    property string name
    property color ink: "#d8d9de"
    property real weight: 1.7
    implicitWidth: 20
    implicitHeight: width
    readonly property var paths: ({
        "mark": "M0 19L4 7H7L3 19ZM5 19L10 4H13L8 19ZM10 19L15.6 2H19C26 2 23 14 16 14H15L13.4 19ZM16 11H17C20 11 21.5 5 19 5H18Z",
        "folder": "M3 19V5Q3 4 4 4H9L11 7H19Q20 7 20 8V10M3 19L6 10H22L19 19Q19 20 18 20H4Q3 20 3 19Z",
        "library": "M4 4V20M8 4V20M12 5V20M16 4L21 19",
        "keys": "M4 5H20Q22 5 22 7V17Q22 19 20 19H4Q2 19 2 17V7Q2 5 4 5ZM6 9H6.1M10 9H10.1M14 9H14.1M18 9H18.1M6 12H6.1M10 12H10.1M14 12H14.1M18 12H18.1M8 15H16",
        "expand": "M4 9V4H9M15 4H20V9M20 15V20H15M9 20H4V15",
        "reduce": "M4 9H9V4M15 4V9H20M20 15H15V20M9 20V15H4",
        "list": "M4 6H5M4 12H5M4 18H5M9 6H21M9 12H21M9 18H21",
        "down": "M6 9L12 15L18 9",
        "left": "M15 6L9 12L15 18",
        "right": "M9 6L15 12L9 18",
        "prev": "M5 5H7V19H5ZM9 12L19 5V19Z",
        "next": "M17 5H19V19H17ZM15 12L5 5V19Z",
        "play": "M6 4Q6 2 8 3L21 11Q22.5 12 21 13L8 21Q6 22 6 20Z",
        "pause": "M6 4H10V20H6ZM14 4H18V20H14Z",
        "back": "M3.3 8A9.2 9.2 0 1 1 3.4 16M3 3.5V8H7.5",
        "ahead": "M20.7 8A9.2 9.2 0 1 0 20.6 16M21 3.5V8H16.5",
        "minus": "M5 12H19",
        "plus": "M5 12H19M12 5V19",
        "close": "M6 6L18 18M6 18L18 6",
        "book": "M12 6Q8 3 2 5V19Q8 17 12 20Q16 17 22 19V5Q16 3 12 6V20",
        "page": "M6 3H15L20 8V20Q20 21 19 21H6Q5 21 5 20V4Q5 3 6 3ZM14 3V9H20M9 13H16M9 17H14",
        "clock": "M21.5 12A9.5 9.5 0 1 0 2.5 12A9.5 9.5 0 1 0 21.5 12M12 7V12L15.5 14",
        "check": "M4 12L9 17L20 6",
        "replay": "M3 10A9 9 0 1 1 4 17M3 4V10H9"
    })
    readonly property bool solid: ["play", "pause", "prev", "next", "mark"].includes(name)
    Shape {
        width: 24
        height: 24
        transform: Scale { xScale: icon.width / 24; yScale: icon.height / 24 }
        ShapePath {
            strokeWidth: icon.solid ? -1 : icon.weight
            strokeColor: icon.ink
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            fillColor: icon.solid ? icon.ink : "transparent"
            PathSvg { path: icon.paths[icon.name] ?? "" }
        }
    }
    Text {
        visible: icon.name === "back" || icon.name === "ahead"
        anchors.centerIn: parent
        color: icon.ink
        text: "10"
        font.pixelSize: Math.round(icon.width * 0.39)
        font.weight: Font.DemiBold
    }
}
