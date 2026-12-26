import QtQuick
import QtQuick.Layouts
import "."

Rectangle {
    id: root

    property QtObject agent
    readonly property string agentState: agent ? agent.state : ""
    readonly property bool running: agentState === "idle" || agentState === "working"

    implicitHeight: 60
    color: Theme.surface

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        spacing: 12

        Avatar {
            Layout.preferredWidth: 32
            Layout.preferredHeight: 32
            name: root.agent ? root.agent.name : ""
            presence: root.agentState
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            Text {
                objectName: "headerName"
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: root.agent ? root.agent.name : ""
                color: Theme.text
                font.pixelSize: 17
                font.weight: Font.Bold
            }

            Text {
                objectName: "headerState"
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: root.agentState === "unknown" ? "unknown, docker does not answer" : root.agentState
                color: Theme.textMuted
                font.pixelSize: Theme.smallSize
            }
        }

        ContextGauge {
            Layout.fillWidth: false
            tokens: root.agent ? root.agent.contextTokens : 0
            window: root.agent ? root.agent.contextWindow : 0
            percent: root.agent ? root.agent.contextPercent : 0
        }

        FlatButton {
            objectName: "powerButton"
            text: root.agentState === "starting" ? "Starting…" : (root.agentState === "stopping" ? "Stopping…" : (root.running ? "Stop" : "Start"))
            enabled: root.agent && !root.agent.busy && root.agentState !== "unknown"
            primary: !root.running && root.agentState !== "stopping"
            onClicked: root.running ? root.agent.stop() : root.agent.start()
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.line
    }
}
