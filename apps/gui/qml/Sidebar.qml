import QtQuick
import QtQuick.Layouts
import "."

Item {
    id: root

    property QtObject guild
    property QtObject appearance

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 26
            Layout.rightMargin: 16
            Layout.topMargin: 22
            Layout.bottomMargin: 20

            Text {
                Layout.fillWidth: true
                text: "Guild"
                color: Theme.deskInk
                font.pixelSize: 26
                font.weight: Font.Black
                font.letterSpacing: -0.6
            }

            NightSwitch {
                objectName: "nightSwitch"
                dark: root.appearance ? root.appearance.dark : false
                onClicked: root.appearance.dark = !root.appearance.dark
            }
        }

        ListView {
            objectName: "agentList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 12
            clip: true
            spacing: 4
            boundsBehavior: Flickable.StopAtBounds
            model: root.guild ? root.guild.agents : null

            delegate: AgentCard {
                required property QtObject agent

                width: ListView.view.width
                agentModel: agent
                selected: root.guild && root.guild.current === agent
                onClicked: root.guild.select(agent.name)
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 26
            Layout.rightMargin: 22
            Layout.topMargin: 12
            Layout.bottomMargin: 20
            text: root.guild ? root.guild.home : ""
            elide: Text.ElideLeft
            color: Theme.deskMuted
            font.pixelSize: 11
        }
    }
}
