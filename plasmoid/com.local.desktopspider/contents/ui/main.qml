import QtQuick
import QtQuick.Layouts
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasma5support as P5Support
import org.kde.plasma.plasmoid

PlasmoidItem {
    id: root

    property bool spiderRunning: false
    readonly property string toggleScript: "sh -c 'exec \"$HOME/.local/bin/desktop-spider-toggle\" \"$1\"' _"

    implicitWidth: 32
    implicitHeight: 32
    preferredRepresentation: compactRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground

    toolTipMainText: root.spiderRunning ? "Desktop Spider: On" : "Desktop Spider: Off"
    toolTipSubText: root.spiderRunning
        ? "Click to hide the hanging spider"
        : "Click to show the hanging spider"

    function refreshStatus() {
        execSource.connectSource(root.toggleScript + " status")
    }

    function toggleSpider() {
        root.spiderRunning = !root.spiderRunning
        execSource.connectSource(root.toggleScript + " toggle")
        recheckTimer.restart()
    }

    P5Support.DataSource {
        id: execSource
        engine: "executable"
        onNewData: function(sourceName, data) {
            const out = (data["stdout"] || "").trim()
            if (out === "on") {
                root.spiderRunning = true
            } else if (out === "off") {
                root.spiderRunning = false
            }
            disconnectSource(sourceName)
        }
    }

    Timer {
        interval: 2000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: root.refreshStatus()
    }

    Timer {
        id: recheckTimer
        interval: 450
        running: false
        repeat: false
        onTriggered: root.refreshStatus()
    }

    compactRepresentation: Item {
        id: compact
        implicitWidth: 32
        implicitHeight: 32
        Layout.minimumWidth: 32
        Layout.preferredWidth: 32
        Layout.maximumWidth: 36
        Layout.fillHeight: true

        Rectangle {
            anchors.centerIn: parent
            width: 28
            height: 28
            radius: 7
            color: mouseArea.pressed
                ? Qt.rgba(1, 1, 1, 0.24)
                : (mouseArea.containsMouse
                    ? Qt.rgba(1, 1, 1, 0.16)
                    : (root.spiderRunning ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(1, 1, 1, 0.06)))
            border.width: 1
            border.color: root.spiderRunning
                ? Qt.rgba(0.90, 0.22, 0.34, 0.85)
                : Qt.rgba(1, 1, 1, 0.20)

            Image {
                anchors.centerIn: parent
                width: 20
                height: 20
                source: Qt.resolvedUrl("../icons/desktop-spider-panel.svg")
                sourceSize: Qt.size(48, 48)
                fillMode: Image.PreserveAspectFit
                smooth: true
                opacity: root.spiderRunning ? 1.0 : 0.72
            }

            Rectangle {
                width: 6
                height: 6
                radius: 3
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.rightMargin: 2
                anchors.bottomMargin: 2
                color: "#e63956"
                border.width: 1
                border.color: "#1e2028"
                visible: root.spiderRunning
            }
        }

        MouseArea {
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.toggleSpider()
        }
    }

    fullRepresentation: Item {
        implicitWidth: 32
        implicitHeight: 32

        Image {
            anchors.centerIn: parent
            width: 22
            height: 22
            source: Qt.resolvedUrl("../icons/desktop-spider-panel.svg")
            sourceSize: Qt.size(48, 48)
            fillMode: Image.PreserveAspectFit
        }

        MouseArea {
            anchors.fill: parent
            onClicked: root.toggleSpider()
        }
    }
}
