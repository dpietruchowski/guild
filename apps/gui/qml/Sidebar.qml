import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "."

Rectangle {
    id: root

    property QtObject guild

    color: Theme.sidebar

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Text {
            Layout.leftMargin: 18
            Layout.topMargin: 18
            text: "Guild"
            color: Theme.sidebarTextStrong
            font.pixelSize: 19
            font.weight: Font.Bold
        }

        Text {
            Layout.leftMargin: 18
            Layout.topMargin: 24
            Layout.bottomMargin: 6
            text: "Agents"
            color: Theme.sidebarTextMuted
            font.pixelSize: 13
            font.weight: Font.DemiBold
        }

        ListView {
            objectName: "agentList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 8
            Layout.rightMargin: 8
            clip: true
            spacing: 2
            boundsBehavior: Flickable.StopAtBounds
            model: root.guild ? root.guild.agents : null

            delegate: AgentRow {
                required property QtObject agent

                width: ListView.view.width
                agentModel: agent
                selected: root.guild && root.guild.current === agent
                onClicked: root.guild.select(agent.name)
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.margins: 18
            text: root.guild ? root.guild.home : ""
            elide: Text.ElideLeft
            color: Theme.sidebarTextMuted
            font.pixelSize: 11
        }
    }
}
