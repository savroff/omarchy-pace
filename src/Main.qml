import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Window
import Pace 1.0

ApplicationWindow {
    id: win
    width: 1040
    height: 720
    minimumWidth: 620
    minimumHeight: 470
    visible: true
    title: qsTr("%1 — Pace").arg(backend.title)
    color: "#111317"
    font.family: "Adwaita Sans"
    font.pixelSize: 15
    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    readonly property color soft: "#a1a7b3"
    readonly property color line: "#292d34"
    readonly property color paper: "#f5f3ed"
    readonly property bool compact: width < 790
    readonly property bool shortWindow: height < 590
    readonly property bool full: visibility === Window.FullScreen
    readonly property bool reading: !panel.visible && !backend.loading
    property int previousMode: Window.Windowed
    property string problem

    function number(value) {
        const lang = translator.language
        return value.toLocaleString(Qt.locale(), 'f', 0)
    }
    function timeLeft() {
        const update = [backend.position, backend.speed, backend.punctuation, backend.finished]
        const seconds = backend.remainingSeconds()
        if (backend.finished) return qsTr("Finished")
        if (seconds < 60) return qsTr("%1 sec left").arg(number(seconds))
        if (seconds < 3600) return qsTr("%1 min left").arg(number(Math.ceil(seconds / 60)))
        return qsTr("%1 h %2 min left").arg(number(Math.floor(seconds / 3600))).arg(number(Math.floor(seconds / 60) % 60))
    }
    function screenMode() {
        if (!full) {
            previousMode = visibility
            showFullScreen()
        } else {
            visibility = previousMode
        }
    }
    function openPicker() {
        panel.close()
        problem = ""
        backend.choose()
    }
    function showSheet(kind) {
        backend.pause()
        panel.kind = kind
        panel.browsePage = backend.page
        panel.open()
    }
    onActiveChanged: if (!active) backend.pause()
    onClosing: backend.save()

    Connections {
        target: backend
        function onError(message) { win.problem = message }
        function onBookChanged() { win.problem = ""; panel.close() }
        function onLoadingChanged() { if (backend.loading) win.problem = "" }
    }

    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+O"; context: Qt.ApplicationShortcut; onActivated: win.openPicker() }
    Shortcut { sequence: "F11"; context: Qt.ApplicationShortcut; onActivated: win.screenMode() }
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: panel.visible ? panel.close() : win.showSheet("help") }
    Shortcut { sequence: "Escape"; context: Qt.ApplicationShortcut; enabled: !panel.visible; onActivated: {
        if (win.problem) win.problem = ""
        else if (win.full) win.screenMode()
        else backend.pause()
    } }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: win.reading; autoRepeat: false; onActivated: backend.toggle() }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.seek(backend.position - 1) }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.seek(backend.position + 1) }
    Shortcut { sequence: "Shift+Left"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.seek(backend.position - 10) }
    Shortcut { sequence: "Shift+Right"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.seek(backend.position + 10) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.speed += 25 }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.speed -= 25 }
    Shortcut { sequence: "PgUp"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.goPage(backend.page - 1) }
    Shortcut { sequence: "PgDown"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.goPage(backend.page + 1) }
    Shortcut { sequence: "Home"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.seek(0) }
    Shortcut { sequence: "End"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: backend.seek(backend.total - 1) }
    Shortcut { sequence: "P"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: win.showSheet("page") }
    Shortcut { sequence: "C"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: win.showSheet("chapters") }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: win.showSheet("library") }
    Shortcut { sequence: "S"; context: Qt.ApplicationShortcut; enabled: win.reading; onActivated: win.showSheet("settings") }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true
        Item {
            id: bar
            width: parent.width
            height: win.shortWindow ? 56 : 70
            Rectangle { width: parent.width; height: 1; color: win.line; anchors.bottom: parent.bottom }
            Row {
                anchors.left: parent.left
                anchors.leftMargin: win.compact ? 20 : 32
                anchors.verticalCenter: parent.verticalCenter
                spacing: 9
                Icon { width: 30; name: "mark"; ink: theme.accent; anchors.verticalCenter: parent.verticalCenter }
                Text {
                    text: qsTr("Pace")
                    font.pixelSize: 23
                    font.weight: Font.Bold
                    font.letterSpacing: -0.8
                    color: win.paper
                    anchors.verticalCenter: parent.verticalCenter
                }
                Item {
                    width: win.compact ? 16 : 38
                    height: 38
                    Rectangle { anchors.centerIn: parent; width: 1; height: 20; color: "#383c44" }
                }
                ActionButton {
                    objectName: "library"
                    symbol: "library"
                    text: qsTr("Library")
                    hint: qsTr("Recent books (L)")
                    onClicked: win.showSheet("library")
                }
            }
            Row {
                anchors.verticalCenter: parent.verticalCenter
                anchors.right: parent.right
                anchors.rightMargin: win.compact ? 20 : 32
                spacing: win.compact ? 4 : 9
                ActionButton {
                    objectName: "settings"
                    text: "Aa"
                    font.pixelSize: 19
                    hint: qsTr("Reading settings (S)")
                    onClicked: win.showSheet("settings")
                }
                ActionButton {
                    symbol: "keys"
                    hint: qsTr("Keyboard shortcuts (?)")
                    onClicked: win.showSheet("help")
                }
                ActionButton {
                    symbol: win.full ? "reduce" : "expand"
                    hint: qsTr("Full screen (F11)")
                    onClicked: win.screenMode()
                }
                Item { width: win.compact ? 1 : 7; height: 1 }
                ActionButton {
                    objectName: "open"
                    symbol: "folder"
                    text: qsTr("Open book")
                    ink: win.paper
                    outline: "#3d424c"
                    surface: "#20242b"
                    hint: qsTr("EPUB, TXT, Markdown, PDF (Ctrl+O)")
                    enabled: !backend.loading
                    onClicked: win.openPicker()
                }
            }
        }

        Item {
            id: body
            anchors.top: bar.bottom
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(960, parent.width - (win.compact ? 48 : Math.max(100, parent.width * 0.145)))
            enabled: !backend.loading
            Item {
                id: details
                width: parent.width
                height: win.shortWindow ? 48 : 64
                y: win.shortWindow ? 15 : Math.min(48, win.height * 0.05)
                Item {
                    id: cover
                    width: Math.round(height * 0.72)
                    height: parent.height
                    Image { visible: backend.sample; anchors.fill: parent; source: "qrc:/cover.svg"; mipmap: true }
                    Rectangle {
                        visible: !backend.sample
                        anchors.fill: parent
                        color: Qt.tint("#13161b", Qt.alpha(theme.accent, 0.22))
                        border.color: Qt.alpha(theme.accent, 0.4)
                        Rectangle { x: 5; height: parent.height; width: 1; color: Qt.alpha(theme.accent, 0.4) }
                        Icon { anchors.centerIn: parent; name: "book"; ink: theme.accent; width: 20 }
                    }
                }
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: cover.right
                    anchors.leftMargin: 16
                    anchors.right: contents.left
                    anchors.rightMargin: 12
                    spacing: 4
                    Text {
                        width: parent.width
                        font.pixelSize: win.compact ? 17 : 20
                        font.weight: Font.DemiBold
                        color: win.paper
                        text: backend.title
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                    }
                    Text {
                        visible: text.length > 0
                        width: parent.width
                        font.pixelSize: 14
                        text: backend.sample ? qsTr("Sample book") : backend.author
                        color: win.soft
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                    }
                }
                ActionButton {
                    id: contents
                    objectName: "contents"
                    anchors.right: parent.right
                    anchors.rightMargin: -10
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(implicitWidth, parent.width * 0.43)
                    symbol: backend.chapters.length > 1 ? "list" : "page"
                    iconSize: 18
                    text: backend.chapters.length > 1 ? qsTr("%1  ·  %2").arg(win.number(backend.chapter + 1)).arg(backend.chapters[backend.chapter] ?? "") : qsTr("View page")
                    arrow: backend.chapters.length > 1
                    hint: backend.chapters.length > 1 ? qsTr("Chapters (C)") : qsTr("View page (P)")
                    onClicked: win.showSheet(backend.chapters.length > 1 ? "chapters" : "page")
                }
            }

            Item {
                id: stage
                anchors.top: details.bottom
                anchors.bottom: stats.top
                width: parent.width
                readonly property int railGap: Math.min(height - (win.shortWindow ? 65 : 106), Math.max(150, backend.fontSize * 2.15))
                readonly property int centerY: Math.round(height / 2) - (win.shortWindow ? 6 : 12)
                Repeater {
                    model: 2
                    delegate: Item {
                        required property int index
                        height: 1
                        width: stage.width
                        y: stage.centerY + (index ? 1 : -1) * Math.round(stage.railGap / 2)
                        Rectangle {
                            anchors.fill: parent
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0; color: "#003a404c" }
                                GradientStop { position: 0.32; color: "#3a404c" }
                                GradientStop { position: 0.68; color: "#3a404c" }
                                GradientStop { position: 1; color: "#003a404c" }
                            }
                        }
                        Rectangle {
                            x: Math.round((parent.width - width) / 2)
                            y: index ? -height + 1 : 0
                            width: 2
                            height: win.shortWindow ? 12 : 18
                            color: theme.accent
                        }
                    }
                }
                FocusWord {
                    id: focusWord
                    objectName: "focusWord"
                    word: backend.word
                    accent: theme.accent
                    width: parent.width
                    height: stage.railGap - (win.shortWindow ? 24 : 36)
                    y: stage.centerY - height / 2
                    font.family: ["Liberation Serif", "Adwaita Sans", "Adwaita Mono"][backend.typeface]
                    font.pixelSize: backend.fontSize
                    Accessible.role: Accessible.StaticText
                    Accessible.name: word
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: backend.toggle()
                }
                Item {
                    id: snippet
                    width: Math.min(parent.width, 690)
                    height: 36
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: stage.centerY + stage.railGap / 2 + (win.shortWindow ? 1 : Math.min(26, stage.height / 18))
                    visible: backend.showContext && !backend.playing
                    clip: true
                    Row {
                        id: content
                        anchors.verticalCenter: parent.verticalCenter
                        x: implicitWidth <= snippet.width ? (snippet.width - implicitWidth) / 2 :
                           Math.min(0, Math.max(snippet.width - implicitWidth, snippet.width / 2 - previous.implicitWidth - current.implicitWidth / 2))
                        Text {
                            id: previous
                            text: { const p = backend.position; return backend.context(true) + (p > 0 ? " " : "") }
                            color: "#878e9b"
                            textFormat: Text.PlainText
                            font.pixelSize: 16
                        }
                        Text {
                            id: current
                            text: backend.word
                            color: win.paper
                            textFormat: Text.PlainText
                            font.weight: Font.DemiBold
                            font.pixelSize: 16
                        }
                        Text {
                            text: { const p = backend.position; return " " + backend.context(false) }
                            color: "#878e9b"
                            textFormat: Text.PlainText
                            font.pixelSize: 16
                        }
                    }
                    Repeater {
                        model: 2
                        delegate: Rectangle {
                            required property int index
                            width: 52
                            height: snippet.height
                            x: index ? snippet.width - width : 0
                            visible: index ? content.x + content.width > snippet.width : content.x < 0
                            rotation: index ? 180 : 0
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0; color: win.color }
                                GradientStop { position: 1; color: Qt.alpha(win.color, 0) }
                            }
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: win.showSheet("page")
                    }
                }
            }
            ReaderControls {
                id: stats
                anchors.bottom: parent.bottom
                anchors.bottomMargin: win.shortWindow ? 16 : Math.min(win.height * 0.055, 56)
                width: parent.width
                host: win
            }
        }
        Rectangle {
            visible: win.problem !== ""
            width: Math.min(parent.width - 30, message.implicitWidth + 86)
            height: message.height + 24
            anchors.horizontalCenter: parent.horizontalCenter
            y: bar.height + 8
            radius: theme.radius
            color: "#342529"
            border.color: "#a55555"
            Text {
                id: message
                anchors.verticalCenter: parent.verticalCenter
                x: 16
                width: parent.width - 68
                wrapMode: Text.Wrap
                color: "#ffd1c9"
                textFormat: Text.PlainText
                text: win.problem
            }
            ActionButton {
                anchors.verticalCenter: parent.verticalCenter
                anchors.right: parent.right
                anchors.rightMargin: 5
                symbol: "close"
                hint: qsTr("Dismiss")
                onClicked: win.problem = ""
            }
        }
        DropArea {
            id: dropZone
            anchors.fill: parent
            onEntered: drag => {
                if (!drag.hasUrls || backend.loading) drag.accepted = false
                else backend.pause()
            }
            onDropped: drop => {
                if (drop.urls.length) {
                    panel.close()
                    backend.drop(drop.urls[0])
                    drop.acceptProposedAction()
                }
            }
        }
        Rectangle {
            visible: dropZone.containsDrag || backend.loading
            color: "#ef111317"
            border.color: theme.accent
            border.width: 2
            radius: theme.radius
            anchors.fill: parent
            Column {
                anchors.centerIn: parent
                spacing: 18
                Icon { anchors.horizontalCenter: parent.horizontalCenter; name: "book"; width: 42; ink: theme.accent }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: backend.loading ? qsTr("Opening book…") : qsTr("Drop a book to read")
                    font.pixelSize: 23
                    color: win.paper
                }
                Text {
                    visible: !backend.loading
                    text: qsTr("EPUB, TXT, Markdown, PDF")
                    color: win.soft
                }
            }
        }
        ReaderPanel { id: panel; host: win }
    }
}
