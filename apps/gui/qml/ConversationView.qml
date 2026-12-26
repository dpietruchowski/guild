import QtQuick
import QtQuick.Controls
import "."

Item {
    id: root

    property QtObject agent
    property bool followsEnd: true

    signal agentRequested(string name)

    function jumpToEnd() {
        followsEnd = true
        list.positionViewAtEnd()
        Qt.callLater(list.positionViewAtEnd)
    }

    onAgentChanged: jumpToEnd()

    TurnClock {
        id: clock
        agent: root.agent
    }

    ListView {
        id: list
        objectName: "conversation"
        anchors.fill: parent
        clip: true
        cacheBuffer: 1200
        boundsBehavior: Flickable.StopAtBounds
        model: root.agent ? root.agent.conversation : null

        footer: Item {
            width: list.width
            height: clock.running ? 44 : 20

            Text {
                objectName: "activityText"
                visible: clock.running
                x: Math.max(20, (parent.width - Theme.columnWidth) / 2) + Theme.gutter
                y: 12
                text: "Working for " + clock.text
                color: Theme.accent
                font.pixelSize: Theme.quietSize
                font.weight: Font.DemiBold
            }
        }

        onContentHeightChanged: if (root.followsEnd) Qt.callLater(list.positionViewAtEnd)
        onHeightChanged: if (root.followsEnd) Qt.callLater(list.positionViewAtEnd)
        onMovementStarted: root.followsEnd = false
        onMovementEnded: root.followsEnd = atYEnd

        ScrollBar.vertical: ScrollBar {
            onPressedChanged: root.followsEnd = !pressed && list.atYEnd
        }

        delegate: MessageRow {
            x: (ListView.view.width - width) / 2
            width: Math.min(ListView.view.width - 40, Theme.columnWidth)
            onAgentRequested: name => root.agentRequested(name)
            agentStopped: root.agent ? root.agent.state === "stopped" : false
        }
    }

    Column {
        visible: list.count === 0 && root.agent !== null
        anchors.centerIn: parent
        spacing: 18

        Crest {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 84
            name: root.agent ? root.agent.name : ""
        }

        Text {
            objectName: "emptyConversation"
            text: root.agent ? "No messages with " + root.agent.name + " yet" : ""
            color: Theme.textMuted
            font.pixelSize: Theme.textSize
        }
    }

    FlatButton {
        objectName: "jumpToEnd"
        visible: !root.followsEnd && !list.atYEnd
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 12
        text: "↓ Latest"
        onClicked: root.jumpToEnd()
    }
}
