import QtQuick
import "."

Column {
    id: root

    property var peers: []
    property var details
    property string clock
    property bool failed: false
    property bool expanded: false

    signal agentRequested(string name)

    spacing: 8

    Text {
        objectName: "asideSummary"
        width: Math.min(implicitWidth, parent.width)
        text: (root.expanded ? "▾" : "▸") + " worked with " + root.peers.join(", ")
              + (root.clock.length > 0 ? " · " + root.clock : "") + (root.failed ? " · failed" : "")
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: root.failed ? Theme.danger : (area.containsMouse ? Theme.text : Theme.textMuted)
        font.pixelSize: Theme.quietSize

        MouseArea {
            id: area
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.expanded = !root.expanded
        }
    }

    Repeater {
        model: root.expanded ? root.details : null

        Column {
            id: detail

            required property string kind
            required property string author
            required property string body
            required property string richText
            required property var steps
            readonly property bool received: root.peers.includes(author)

            x: 16
            width: root.width - x
            spacing: 4

            Row {
                visible: detail.received
                topPadding: 4
                spacing: 6

                Crest {
                    anchors.verticalCenter: name.verticalCenter
                    width: 13
                    name: detail.author
                }

                Text {
                    id: name
                    objectName: "asidePeer"
                    text: detail.author
                    textFormat: Text.PlainText
                    color: Theme.agentColor(detail.author)
                    font.pixelSize: Theme.quietSize
                    font.weight: Font.DemiBold
                    font.underline: nameArea.containsMouse

                    MouseArea {
                        id: nameArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.agentRequested(detail.author)
                    }
                }
            }

            RichBody {
                objectName: "asideText"
                visible: detail.kind === "message"
                width: parent.width
                text: visible ? detail.richText : ""
                font.pixelSize: 14
            }

            StepsRow {
                visible: detail.kind === "steps"
                width: parent.width
                steps: detail.steps
            }

            Text {
                visible: detail.kind === "failure"
                width: parent.width
                text: detail.body.length > 0 ? "Turn failed: " + detail.body : "Turn failed"
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.danger
                font.pixelSize: 14
            }
        }
    }
}
