import QtQuick
import QtQuick.Layouts
import "."

Item {
    id: root

    required property string kind
    required property string author
    required property string body
    required property string richText
    required property date time
    required property var steps
    required property bool waiting
    required property bool startsGroup
    required property bool startsDay

    property bool agentStopped: false
    property bool expanded: false
    readonly property bool hasTime: !isNaN(time.getTime())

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
                x: 20
                width: parent.width - 40
                height: 1
                color: Theme.line
            }

            Rectangle {
                anchors.centerIn: parent
                width: day.implicitWidth + 28
                height: 26
                radius: 13
                color: Theme.surface
                border.color: Theme.line

                Text {
                    id: day
                    anchors.centerIn: parent
                    text: root.startsDay ? Theme.formatDay(root.time) : ""
                    color: Theme.text
                    font.pixelSize: Theme.smallSize
                    font.weight: Font.DemiBold
                }
            }
        }

        Rectangle {
            width: parent.width
            height: content.height + (root.startsGroup ? 14 : 6)
            color: hover.hovered ? Theme.hover : Theme.surface

            Avatar {
                visible: root.startsGroup
                x: 20
                y: 10
                name: root.author
            }

            Text {
                visible: !root.startsGroup && hover.hovered && root.hasTime
                x: 20
                y: 6
                width: 36
                horizontalAlignment: Text.AlignRight
                text: Qt.formatTime(root.time, "HH:mm")
                color: Theme.textMuted
                font.pixelSize: 11
            }

            Column {
                id: content
                x: 68
                y: root.startsGroup ? 8 : 3
                width: parent.width - x - 20
                spacing: 2

                Row {
                    visible: root.startsGroup
                    spacing: 8

                    Text {
                        id: authorName
                        text: Theme.displayName(root.author)
                        color: Theme.text
                        font.pixelSize: Theme.textSize
                        font.weight: Font.Bold
                    }

                    Text {
                        anchors.baseline: authorName.baseline
                        text: root.hasTime ? Qt.formatTime(root.time, "HH:mm") : ""
                        color: Theme.textMuted
                        font.pixelSize: Theme.smallSize
                    }
                }

                TextEdit {
                    objectName: "messageText"
                    visible: root.kind === "message"
                    width: parent.width
                    text: root.kind === "message" ? root.richText : ""
                    textFormat: TextEdit.RichText
                    wrapMode: TextEdit.Wrap
                    readOnly: true
                    selectByMouse: true
                    color: Theme.text
                    opacity: root.waiting ? 0.55 : 1.0
                    selectionColor: "#c9d5ff"
                    selectedTextColor: Theme.text
                    font.pixelSize: Theme.textSize
                    onLinkActivated: link => {
                        if (link.startsWith("https://") || link.startsWith("http://"))
                            Qt.openUrlExternally(link)
                    }

                    HoverHandler {
                        cursorShape: parent.hoveredLink.length > 0 ? Qt.PointingHandCursor : Qt.IBeamCursor
                    }
                }

                Text {
                    objectName: "waitingText"
                    visible: root.waiting
                    text: root.agentStopped ? "Waiting until the agent is started" : "Waiting for its turn"
                    color: Theme.textMuted
                    font.pixelSize: Theme.smallSize
                    font.italic: true
                }

                Column {
                    visible: root.kind === "steps"
                    width: parent.width
                    spacing: 2

                    Item {
                        width: parent.width
                        height: summary.implicitHeight + 4

                        Text {
                            id: summary
                            objectName: "stepsSummary"
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width
                            text: {
                                if (root.kind !== "steps")
                                    return ""
                                const count = root.steps.length
                                const arrow = count > 1 ? (root.expanded ? "▾ " : "▸ ") : ""
                                return arrow + (count > 1 ? count + " steps" + (root.expanded ? "" : " · " + root.steps[count - 1]) : root.steps[0])
                            }
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            color: Theme.textMuted
                            font.pixelSize: 13
                        }

                        TapHandler {
                            enabled: root.kind === "steps" && root.steps.length > 1
                            onTapped: root.expanded = !root.expanded
                        }

                        HoverHandler {
                            enabled: root.kind === "steps" && root.steps.length > 1
                            cursorShape: Qt.PointingHandCursor
                        }
                    }

                    Repeater {
                        model: root.kind === "steps" && root.expanded ? root.steps : []

                        Text {
                            required property string modelData

                            x: 16
                            width: parent.width - x
                            text: modelData
                            textFormat: Text.PlainText
                            wrapMode: Text.WrapAnywhere
                            color: Theme.textMuted
                            font.family: Theme.monospace
                            font.pixelSize: Theme.smallSize
                        }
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
            }
        }
    }
}
