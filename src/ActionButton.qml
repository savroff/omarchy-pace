import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

AbstractButton {
    id: button
    property string symbol
    property string hint
    property color ink: "#d2d4dc"
    property color surface: "transparent"
    property color outline: "transparent"
    property bool circle: false
    property bool arrow: false
    property real iconSize: 20
    property int gap: 8

    Accessible.name: hint || text
    hoverEnabled: true
    focusPolicy: Qt.NoFocus
    implicitWidth: Math.max(38, (symbol ? iconSize + (text ? gap : 0) : 0) + (arrow ? gap + 16 : 0) + (text ? caption.implicitWidth + 26 : 10))
    implicitHeight: 38
    font.pixelSize: 14
    font.weight: Font.Medium
    opacity: enabled ? 1 : 0.34
    Material.roundedScale: theme.radius
    ToolTip.text: hint
    ToolTip.visible: hovered && !pressed && hint.length > 0
    ToolTip.delay: 600

    background: Rectangle {
        color: button.surface
        radius: button.circle ? height / 2 : theme.radius
        border.color: button.outline
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: button.down ? "#26ffffff" : button.hovered ? "#12ffffff" : "transparent"
        }
    }
    contentItem: Item {
        Row {
            id: content
            anchors.centerIn: parent
            spacing: button.gap
            Icon {
                visible: button.symbol.length > 0
                anchors.verticalCenter: parent.verticalCenter
                name: button.symbol
                width: button.iconSize
                ink: button.ink
            }
            Text {
                id: caption
                visible: button.text.length > 0
                anchors.verticalCenter: parent.verticalCenter
                color: button.ink
                text: button.text
                font: button.font
                textFormat: Text.PlainText
                width: Math.min(implicitWidth, Math.max(0, button.width - 22 -
                           (button.symbol ? button.iconSize + button.gap : 0) - (button.arrow ? 16 + button.gap : 0)))
                elide: Text.ElideRight
            }
            Icon {
                visible: button.arrow
                name: "down"
                width: 16
                ink: button.ink
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }
}
