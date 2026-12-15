import QtQuick
import Quickshell
import Quickshell.Io
import qs.Commons as Commons
import qs.Ui as Ui

Ui.BarWidget {
    id: root
    moduleName: "io.github.savroff.pace"
    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight

    readonly property bool installed: {
        // Refresh when the desktop entry is added or removed.
        const count = DesktopEntries.applications.values.length
        return count > 0 && !!DesktopEntries.byId("pace")
    }
    readonly property int percent: {
        // A book title or file path should never appear on a shared screen.
        const match = /^progressPercent=(100|[0-9]{1,2})\r?$/m.exec(progressFile.text())
        return match ? Number(match[1]) : -1
    }

    Commons.Translations {
        id: strings
        directory: Qt.resolvedUrl("i18n")
    }

    FileView {
        id: progressFile
        path: root.installed ? (Quickshell.env("XDG_DATA_HOME") ||
              Quickshell.env("HOME") + "/.local/share") + "/pace/progress.ini" : ""
        printErrors: false
        watchChanges: true
        onFileChanged: reload()
    }

    Ui.BarIconButton {
        id: button
        anchors.fill: parent
        bar: root.bar
        text: "\uf02d"
        tooltipText: !root.installed ? strings.t("install")
                     : root.percent < 0 ? strings.t("open")
                     : strings.t("resume").arg(Commons.I18n.formatNumber(root.percent, 0))
        onTooltipHoveredChanged: if (tooltipHovered && root.installed) progressFile.reload()
        onPressed: function(mouseButton) {
            const api = root.bar as Ui.PluginBarApi
            if (mouseButton !== Qt.LeftButton || !api) return
            if (root.installed)
                api.run("omarchy launch or focus '^pace$' pace")
            else
                Qt.openUrlExternally(Qt.resolvedUrl("../README.md"))
        }

        Rectangle {
            visible: root.installed && root.percent >= 0
            readonly property int thickness: Math.max(1, Commons.Style.space(2))
            width: root.vertical ? thickness : button.iconSize
            height: root.vertical ? button.iconSize : thickness
            x: root.vertical ? parent.width - width - thickness : (parent.width - width) / 2
            y: root.vertical ? (parent.height - height) / 2 : parent.height - height - thickness
            color: Qt.alpha(button.foreground, 0.24)

            Rectangle {
                width: root.vertical ? parent.width : parent.width * Math.max(0, root.percent) / 100
                height: root.vertical ? parent.height * Math.max(0, root.percent) / 100 : parent.height
                anchors.bottom: parent.bottom
                color: button.foreground
            }
        }
    }
}
