import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "."

ApplicationWindow {
    id: window

    required property QtObject guild
    required property QtObject appearance
    readonly property QtObject agent: guild ? guild.current : null

    width: 1100
    height: 740
    minimumWidth: 680
    minimumHeight: 420
    visible: true
    title: agent ? agent.name + " – Guild" : "Guild"
    color: Theme.desk

    Binding {
        target: Theme
        property: "dark"
        value: window.appearance ? window.appearance.dark : false
    }

    Binding {
        target: Theme
        property: "accent"
        value: Theme.agentColor(window.agent ? window.agent.name : "")
        when: window.agent !== null
    }

    Shortcut {
        sequence: "Alt+Up"
        onActivated: window.guild.selectNeighbour(-1)
    }

    Shortcut {
        sequence: "Alt+Down"
        onActivated: window.guild.selectNeighbour(1)
    }

    Sidebar {
        id: sidebar
        width: 256
        height: parent.height
        guild: window.guild
        appearance: window.appearance
    }

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: sidebar.width
        anchors.topMargin: 12
        anchors.rightMargin: 12
        anchors.bottomMargin: 12
        radius: 16
        color: Theme.surface

        ColumnLayout {
            anchors.fill: parent
            visible: window.agent !== null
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
            }

            Composer {
                Layout.fillWidth: true
                agent: window.agent
                onSent: conversation.jumpToEnd()
            }
        }

        Item {
            visible: window.agent === null
            anchors.fill: parent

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
