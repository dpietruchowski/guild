import QtQuick
import QtQuick.Layouts
import "."

Item {
    id: root

    property QtObject agent
    readonly property string agentState: agent ? agent.state : ""
    readonly property bool running: agentState === "idle" || agentState === "working"

    implicitHeight: 76

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 24
        anchors.rightMargin: 20
        spacing: 14

        Crest {
            Layout.preferredWidth: 38
            Layout.preferredHeight: 44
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
                font.pixelSize: 23
                font.weight: Font.Bold
                font.letterSpacing: -0.4
            }

            Text {
                objectName: "headerState"
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: root.agentState === "unknown" ? "unknown, docker does not answer" : root.agentState
                color: Theme.textMuted
                font.pixelSize: Theme.quietSize
            }
        }

        ContextGauge {
            Layout.fillWidth: false
            compact: root.width < 480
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
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        color: Theme.line
    }
}
