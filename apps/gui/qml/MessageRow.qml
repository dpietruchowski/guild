import QtQuick
import "."

Item {
    id: root

    required property string kind
    required property string author
    required property string peer
    required property string body
    required property string richText
    required property date time
    required property var steps
    required property bool waiting
    required property bool startsGroup
    required property bool startsDay

    property bool agentStopped: false
    readonly property bool written: kind === "message" && author === "user"
    readonly property string clock: isNaN(time.getTime()) ? "" : Qt.formatTime(time, "HH:mm")

    signal agentRequested(string name)

    implicitHeight: column.implicitHeight
    height: implicitHeight

    HoverHandler {
        id: hover
    }

    Column {
        id: column
        width: parent.width

        Item {
            visible: root.startsDay
            width: parent.width
            height: 44

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 1
                color: Theme.line
            }

            Rectangle {
                anchors.centerIn: parent
                width: day.implicitWidth + 24
                height: 24
                color: Theme.surface

                Text {
                    id: day
                    anchors.centerIn: parent
                    text: root.startsDay ? Theme.formatDay(root.time) : ""
                    color: Theme.textMuted
                    font.pixelSize: Theme.smallSize
                }
            }
        }

        Item {
            width: 1
            height: root.startsGroup ? 14 : 4
        }

        Item {
            visible: root.written
            width: parent.width
            height: visible ? bubble.height : 0

            Rectangle {
                id: bubble
                objectName: "bubble"
                anchors.right: parent.right
                width: writtenText.width + 28
                height: writtenText.implicitHeight + 18
                radius: 14
                color: Theme.bubble
                opacity: root.waiting ? 0.6 : 1.0

                RichBody {
                    id: writtenText
                    objectName: "messageText"
                    x: 14
                    y: 9
                    width: Math.min(Math.ceil(implicitWidth), column.width * 0.75 - 28)
                    text: root.written ? root.richText : ""
                }
            }

            Text {
                anchors.right: bubble.left
                anchors.rightMargin: 8
                anchors.bottom: bubble.bottom
                anchors.bottomMargin: 9
                text: root.clock
                color: Theme.textMuted
                font.pixelSize: 11
            }
        }

        Item {
            visible: root.kind === "message" && !root.written
            width: parent.width
            height: visible ? answer.implicitHeight : 0

            RichBody {
                id: answer
                objectName: "messageText"
                width: parent.width - 48
                text: parent.visible ? root.richText : ""
            }

            Text {
                visible: hover.hovered
                anchors.right: parent.right
                y: 3
                text: root.clock
                color: Theme.textMuted
                font.pixelSize: 11
            }
        }

        Loader {
            active: root.kind === "mail"
            visible: active
            width: parent.width
            sourceComponent: MailRow {
                peer: root.peer
                body: root.body
                richText: root.richText
                outgoing: root.author !== root.peer
                opacity: root.waiting ? 0.6 : 1.0
                onAgentRequested: name => root.agentRequested(name)
            }
        }

        Loader {
            active: root.kind === "steps"
            visible: active
            width: parent.width
            sourceComponent: StepsRow {
                steps: root.steps
            }
        }

        Text {
            objectName: "failureText"
            visible: root.kind === "failure"
            width: parent.width
            text: root.body.length > 0 ? "Turn failed: " + root.body : "Turn failed"
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            color: Theme.danger
            font.pixelSize: 14
        }

        Text {
            objectName: "waitingText"
            visible: root.waiting
            width: parent.width
            topPadding: 3
            horizontalAlignment: root.written ? Text.AlignRight : Text.AlignLeft
            text: root.agentStopped ? "Waiting until the agent is started" : "Waiting for its turn"
            color: Theme.textMuted
            font.pixelSize: Theme.smallSize
            font.italic: true
        }
    }
}
