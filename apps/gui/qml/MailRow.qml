import QtQuick
import "."

Column {
    id: root

    property string peer
    property string body
    property string richText
    property bool outgoing: false
    property bool expanded: false

    signal agentRequested(string name)

    spacing: 6

    Item {
        width: parent.width
        height: 22

        TapHandler {
            onTapped: root.expanded = !root.expanded
        }

        HoverHandler {
            id: hover
            cursorShape: Qt.PointingHandCursor
        }

        Row {
            id: route
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6

            Text {
                text: root.outgoing ? "↗ to" : "↙ from"
                color: Theme.textMuted
                font.pixelSize: Theme.quietSize
            }

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 8
                height: 8
                radius: 4
                color: Theme.agentColor(root.peer)
            }

            Text {
                objectName: "mailPeer"
                text: root.peer
                textFormat: Text.PlainText
                color: Theme.agentColor(root.peer)
                font.pixelSize: Theme.quietSize
                font.weight: Font.DemiBold
                font.underline: peerArea.containsMouse

                MouseArea {
                    id: peerArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.agentRequested(root.peer)
                }
            }
        }

        Text {
            objectName: "mailPreview"
            anchors.top: route.top
            anchors.left: route.right
            anchors.leftMargin: 8
            anchors.right: parent.right
            text: root.expanded ? "▾" : root.body.replace(/\s+/g, " ")
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: hover.hovered ? Theme.text : Theme.textMuted
            font.pixelSize: Theme.quietSize
        }
    }

    Item {
        visible: root.expanded
        width: parent.width
        height: visible ? full.implicitHeight + 4 : 0

        Rectangle {
            width: 3
            height: parent.height
            radius: 1.5
            color: Theme.agentColor(root.peer)
            opacity: 0.5
        }

        RichBody {
            id: full
            objectName: "mailText"
            x: 14
            width: parent.width - x
            text: root.expanded ? root.richText : ""
            font.pixelSize: 14
        }
    }
}
