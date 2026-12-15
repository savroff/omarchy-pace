import QtQuick
import QtQuick.Controls

Item {
    id: controls
    required property var host
    readonly property bool small: width < 720
    height: host.shortWindow ? 110 : 148
    readonly property real fraction: backend.finished ? 1 : backend.position / backend.total
    readonly property int pageNumber: { const change = backend.total; return backend.pageNumber(backend.page) }
    readonly property int pageWord: backend.position - backend.pageStart(backend.page) + 1
    readonly property int pageLength: { const change = backend.total; return backend.pageLength(backend.page) }

    Row {
        height: 36
        anchors.left: parent.left
        anchors.leftMargin: -12
        spacing: 2
        ActionButton {
            objectName: "page"
            iconSize: 17
            symbol: "page"
            height: 36
            text: qsTr("Page %1 of %2").arg(host.number(controls.pageNumber)).arg(host.number(backend.pageCount))
            hint: backend.pdf ? qsTr("View PDF text (P)") : qsTr("View reading page (P)")
            onClicked: host.showSheet("page")
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            color: host.soft
            text: qsTr("Word %1 of %2").arg(host.number(controls.pageWord)).arg(host.number(controls.pageLength))
            font.pixelSize: 14
        }
    }
    Row {
        height: 36
        spacing: 9
        anchors.right: parent.right
        Icon { name: "clock"; width: 16; ink: host.soft; anchors.verticalCenter: parent.verticalCenter }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: host.timeLeft()
            font.pixelSize: 14
            color: host.soft
        }
        Item { width: 5; height: 1 }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            color: theme.accent
            font.pixelSize: 14
            font.weight: Font.DemiBold
            text: qsTr("%1%").arg(host.number(Math.floor(controls.fraction * 100)))
        }
    }
    Item {
        width: parent.width
        height: 24
        y: host.shortWindow ? 31 : 37
        Rectangle {
            height: 4
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            radius: Math.min(2, theme.radius)
            color: "#363b45"
            Rectangle {
                height: parent.height
                width: parent.width * controls.fraction
                radius: parent.radius
                color: theme.accent
            }
        }
        Rectangle {
            x: (parent.width - width) * controls.fraction
            anchors.verticalCenter: parent.verticalCenter
            height: scrub.containsMouse ? 15 : 12
            width: height
            radius: height / 2
            color: theme.accent
        }
        MouseArea {
            id: scrub
            objectName: "scrub"
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            function target(pos) {
                const fraction = Math.min(1, Math.max(0, (pos - 6) / (width - 12)))
                return Math.round(fraction * (backend.total - 1))
            }
            function jump(pos) { backend.seek(target(pos)) }
            onPressed: event => jump(event.x)
            onPositionChanged: event => { if (pressed) jump(event.x) }
            ToolTip.visible: containsMouse
            ToolTip.text: qsTr("Word %1 of %2").arg(host.number(target(mouseX) + 1)).arg(host.number(backend.total))
        }
    }
    Item {
        height: host.shortWindow ? 52 : 64
        anchors.bottom: parent.bottom
        width: parent.width
        Rectangle {
            id: rate
            height: 42
            anchors.verticalCenter: parent.verticalCenter
            color: "#1d2027"
            border.color: "#333741"
            radius: theme.radius
            width: rateRow.implicitWidth + 4
            Row {
                id: rateRow
                anchors.centerIn: parent
                ActionButton {
                    objectName: "slower"
                    symbol: "minus"
                    iconSize: 17
                    width: controls.small ? 30 : 38
                    hint: qsTr("Slower (↓)")
                    autoRepeat: true
                    onClicked: backend.speed -= 25
                    enabled: backend.speed > 50
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    width: controls.small ? 73 : 96
                    font.pixelSize: controls.small ? 13 : 15
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                    color: host.paper
                    text: qsTr("%1 WPM").arg(host.number(backend.speed))
                }
                ActionButton {
                    objectName: "faster"
                    symbol: "plus"
                    iconSize: 17
                    width: controls.small ? 30 : 38
                    hint: qsTr("Faster (↑)")
                    autoRepeat: true
                    onClicked: backend.speed += 25
                    enabled: backend.speed < 1200
                }
            }
        }
        Row {
            id: transport
            anchors.centerIn: parent
            spacing: controls.small ? 4 : 15
            ActionButton {
                anchors.verticalCenter: parent.verticalCenter
                symbol: "back"
                iconSize: 24
                hint: qsTr("Back 10 words (Shift+←)")
                onClicked: backend.seek(backend.position - 10)
            }
            ActionButton {
                anchors.verticalCenter: parent.verticalCenter
                symbol: "prev"
                iconSize: 24
                hint: qsTr("Previous word (←)")
                onClicked: backend.seek(backend.position - 1)
            }
            ActionButton {
                objectName: "play"
                width: height
                height: host.shortWindow ? 52 : 62
                anchors.verticalCenter: parent.verticalCenter
                symbol: backend.playing ? "pause" : backend.finished ? "replay" : "play"
                iconSize: backend.finished ? 24 : 27
                surface: theme.accent
                ink: theme.accentForeground
                circle: true
                hint: backend.playing ? qsTr("Pause (Space)") : backend.finished ? qsTr("Read again (Space)") : qsTr("Play (Space)")
                onClicked: backend.toggle()
            }
            ActionButton {
                anchors.verticalCenter: parent.verticalCenter
                symbol: "next"
                iconSize: 24
                hint: qsTr("Next word (→)")
                onClicked: backend.seek(backend.position + 1)
            }
            ActionButton {
                anchors.verticalCenter: parent.verticalCenter
                symbol: "ahead"
                iconSize: 24
                hint: qsTr("Forward 10 words (Shift+→)")
                onClicked: backend.seek(backend.position + 10)
            }
        }
        Row {
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: parent.right
            spacing: 9
            Icon { visible: !controls.small; name: "book"; width: 18; ink: host.soft; anchors.verticalCenter: parent.verticalCenter }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("%n words read", "", backend.wordsRead)
                color: host.soft
                font.pixelSize: 14
                width: Math.min(implicitWidth, (controls.width - transport.width) / 2 - (controls.small ? 5 : 42))
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignRight
            }
        }
    }
}
