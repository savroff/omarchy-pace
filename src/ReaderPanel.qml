import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

Popup {
    id: sheet
    required property var host
    property string kind
    property int browsePage
    readonly property bool pageView: kind === "page"
    readonly property bool library: kind === "library"
    readonly property bool settings: kind === "settings"
    readonly property bool help: kind === "help"
    readonly property string heading: pageView
        ? (backend.pdf ? qsTr("PDF page %1 of %2") : qsTr("Reading page %1 of %2"))
            .arg(host.number(backend.pageNumber(browsePage))).arg(host.number(backend.pageCount))
        : library ? qsTr("Library") : settings ? qsTr("Reading settings") : help ? qsTr("Keyboard shortcuts") : qsTr("Chapters")

    objectName: "sheet"
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(host.width - 44, pageView ? 710 : 496)
    height: Math.min(host.height - 44, 100 + (pageView ? 550 : settings ? 292 : help ? 464 :
                     library ? 105 + (1 + backend.recent.length) * 62 : backend.chapters.length * 52))
    modal: true
    enter: Transition {}
    exit: Transition {}
    focus: true
    padding: 24
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    Material.roundedScale: theme.radius
    Overlay.modal: Rectangle { color: "#ac06080b" }
    background: Rectangle { color: "#1a1d23"; radius: theme.radius; border.color: "#3d424c" }
    contentItem: ColumnLayout {
        spacing: 16
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true
        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                color: host.paper
                text: sheet.heading
                font.pixelSize: 21
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            ActionButton {
                objectName: "dismiss"
                symbol: "close"
                hint: qsTr("Close (Esc)")
                onClicked: sheet.close()
            }
        }
        Loader {
            active: sheet.visible
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            sourceComponent: sheet.pageView ? pagePanel : sheet.settings ? preferences : sheet.help ? helpPanel : listPanel
        }
    }

    Component {
        id: listPanel
        ColumnLayout {
            spacing: 12
            ListView {
                id: entries
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 0
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: sheet.library ? backend.recent.concat([{"title": qsTr("The Light Between Islands"), "path": ""}]) : backend.chapters
                currentIndex: sheet.library ? -1 : backend.chapter
                ScrollBar.vertical: ScrollBar {}
                delegate: Rectangle {
                    id: entry
                    required property int index
                    required property var modelData
                    readonly property bool chosen: ListView.isCurrentItem
                    width: entries.width - 10
                    height: sheet.library ? 62 : 52
                    radius: theme.radius
                    color: target.containsMouse ? "#30353e" : chosen ? Qt.alpha(theme.accent, 0.1) : "transparent"
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 14
                        Icon {
                            visible: sheet.library
                            name: "book"
                            ink: theme.accent
                        }
                        Text {
                            visible: !sheet.library
                            text: host.number(entry.index + 1)
                            color: entry.chosen ? theme.accent : host.soft
                            font.pixelSize: 14
                        }
                        Column {
                            spacing: 4
                            Layout.fillWidth: true
                            Text {
                                width: parent.width
                                color: entry.chosen ? theme.accent : host.paper
                                font.pixelSize: 16
                                text: sheet.library ? entry.modelData.title : entry.modelData
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                            }
                            Text {
                                width: parent.width
                                visible: sheet.library
                                text: sheet.library ? entry.modelData.path || qsTr("Sample book") : ""
                                textFormat: Text.PlainText
                                elide: Text.ElideMiddle
                                color: host.soft
                                font.pixelSize: 13
                            }
                        }
                        Icon { name: entry.chosen ? "check" : "right"; ink: entry.chosen ? theme.accent : host.soft; width: 17 }
                    }
                    MouseArea {
                        id: target
                        objectName: "entry" + entry.index
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (!sheet.library) backend.goChapter(entry.index)
                            else if (entry.modelData.path) backend.openFile(entry.modelData.path)
                            else backend.example()
                            sheet.close()
                        }
                    }
                }
            }
            Text {
                visible: sheet.library
                Layout.fillWidth: true
                text: qsTr("Drop an EPUB, TXT, Markdown, or PDF file into the reader.")
                color: host.soft
                font.pixelSize: 14
                wrapMode: Text.Wrap
            }
            ActionButton {
                visible: sheet.library
                Layout.fillWidth: true
                text: qsTr("Open book")
                symbol: "folder"
                surface: theme.accent
                ink: theme.accentForeground
                onClicked: host.openPicker()
            }
        }
    }
    Component {
        id: pagePanel
        ColumnLayout {
            spacing: 16
            Flickable {
                id: passage
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentHeight: paragraph.height
                ScrollBar.vertical: ScrollBar {}
                function positionPage() {
                    const relative = sheet.browsePage === backend.page ?
                        (backend.position - backend.pageStart(backend.page)) / backend.pageLength(backend.page) : 0
                    contentY = Math.max(0, Math.min(contentHeight - height, contentHeight * relative - height / 2))
                }
                onContentHeightChanged: Qt.callLater(positionPage)
                Component.onCompleted: Qt.callLater(positionPage)
                Text {
                    id: paragraph
                    objectName: "passage"
                    width: passage.width - 14
                    text: backend.pageText(sheet.browsePage, theme.accent)
                    textFormat: Text.RichText
                    font.family: "Liberation Serif"
                    font.pixelSize: 21
                    lineHeight: 1.4
                    wrapMode: Text.Wrap
                    onLinkActivated: link => {
                        backend.seek(Number(link))
                        sheet.close()
                    }
                    HoverHandler { cursorShape: paragraph.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Text {
                    Layout.fillWidth: true
                    color: host.soft
                    text: qsTr("Select a word to continue from there.")
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                }
                ActionButton {
                    objectName: "pagePrev"
                    symbol: "left"
                    enabled: sheet.browsePage > 0
                    hint: qsTr("Previous page")
                    outline: "#414650"
                    onClicked: { sheet.browsePage--; passage.positionPage() }
                }
                ActionButton {
                    objectName: "pageNext"
                    symbol: "right"
                    enabled: sheet.browsePage + 1 < backend.readablePages
                    hint: qsTr("Next page")
                    outline: "#414650"
                    onClicked: { sheet.browsePage++; passage.positionPage() }
                }
            }
        }
    }
    Component {
        id: preferences
        ColumnLayout {
            spacing: 12
            RowLayout {
                spacing: 6
                Repeater {
                    model: [qsTr("Serif"), qsTr("Sans"), qsTr("Mono")]
                    delegate: ActionButton {
                        required property int index
                        required property string modelData
                        Layout.fillWidth: true
                        objectName: "family" + index
                        text: modelData
                        font.family: ["Liberation Serif", "Adwaita Sans", "Adwaita Mono"][index]
                        font.pixelSize: 17
                        surface: backend.typeface === index ? Qt.alpha(theme.accent, 0.1) : "#22262e"
                        outline: backend.typeface === index ? theme.accent : "#343943"
                        ink: backend.typeface === index ? theme.accent : host.paper
                        onClicked: backend.typeface = index
                    }
                }
            }
            RowLayout {
                Text { text: qsTr("Text size"); color: host.paper; Layout.fillWidth: true }
                Text { text: qsTr("%1 px").arg(host.number(backend.fontSize)); color: host.soft }
            }
            Slider {
                Layout.fillWidth: true
                Material.roundedScale: theme.radius
                from: 40
                to: 128
                stepSize: 2
                value: backend.fontSize
                onMoved: backend.fontSize = value
            }
            Switch {
                objectName: "punctuation"
                Material.roundedScale: theme.radius
                text: qsTr("Pause at punctuation")
                checked: backend.punctuation
                onClicked: backend.punctuation = checked
            }
            Switch {
                Material.roundedScale: theme.radius
                text: qsTr("Show surrounding text when paused")
                checked: backend.showContext
                onClicked: backend.showContext = checked
            }
        }
    }
    Component {
        id: helpPanel
        ListView {
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}
            model: [
                [qsTr("Play or pause"), "Space"],
                [qsTr("Move one word"), "←   /   →"],
                [qsTr("Move ten words"), "Shift + ←   /   →"],
                [qsTr("Change speed"), "↑   /   ↓"],
                [qsTr("Previous or next page"), "PgUp   /   PgDn"],
                [qsTr("First or last word"), "Home   /   End"],
                [qsTr("View page"), "P"],
                [qsTr("Chapters"), "C"],
                [qsTr("Library"), "L"],
                [qsTr("Open book"), "Ctrl + O"],
                [qsTr("Reading settings"), "S"],
                [qsTr("Full screen"), "F11"],
                [qsTr("Keyboard shortcuts"), "?"],
                [qsTr("Close or leave full screen"), "Esc"],
                [qsTr("Quit"), "Q"]
            ]
            delegate: RowLayout {
                required property var modelData
                width: ListView.view.width - 12
                height: 30
                Text { Layout.fillWidth: true; color: host.paper; text: modelData[0]; font.pixelSize: 15 }
                Text { color: theme.accent; text: modelData[1]; font.pixelSize: 14; font.family: "Adwaita Mono" }
            }
        }
    }
}
