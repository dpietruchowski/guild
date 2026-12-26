import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "."

ApplicationWindow {
    id: window

    required property QtObject guild
    readonly property QtObject agent: guild ? guild.current : null

    width: 1100
    height: 740
    minimumWidth: 680
    minimumHeight: 420
    visible: true
    title: agent ? agent.name + " – Guild" : "Guild"
    color: Theme.surface

    Shortcut {
        sequence: "Alt+Up"
        onActivated: window.guild.selectNeighbour(-1)
    }

    Shortcut {
        sequence: "Alt+Down"
        onActivated: window.guild.selectNeighbour(1)
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            Layout.preferredWidth: 240
            Layout.fillHeight: true
            guild: window.guild
        }

        ColumnLayout {
            visible: window.agent !== null
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            ConversationHeader {
                Layout.fillWidth: true
                agent: window.agent
            }

            ConversationView {
                id: conversation
                Layout.fillWidth: true
                Layout.fillHeight: true
                agent: window.agent
                onAgentRequested: name => window.guild.select(name)
            }

            Composer {
                Layout.fillWidth: true
                agent: window.agent
                onSent: conversation.jumpToEnd()
            }
        }

        Item {
            visible: window.agent === null
            Layout.fillWidth: true
            Layout.fillHeight: true

            Text {
                objectName: "noAgents"
                anchors.centerIn: parent
                width: parent.width - 80
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: "No agents in " + (window.guild ? window.guild.home : "") + "\nGUILD_HOME selects the workspace."
                color: Theme.textMuted
                font.pixelSize: Theme.textSize
            }
        }
    }
}
