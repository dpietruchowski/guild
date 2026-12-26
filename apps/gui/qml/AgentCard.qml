import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "."

ItemDelegate {
    id: root

    property QtObject agentModel
    property bool selected: false

    readonly property string agentName: agentModel ? agentModel.name : ""
    readonly property string agentState: agentModel ? agentModel.state : ""
    readonly property int unread: agentModel ? agentModel.unread : 0
    readonly property int queued: agentModel ? agentModel.queued : 0
    readonly property real context: agentModel && agentModel.contextWindow > 0 ? agentModel.contextPercent / 100 : 0

    objectName: "agentRow-" + agentName
    implicitHeight: 80
    topPadding: 0
    bottomPadding: 0
    leftPadding: 14
    rightPadding: 16
    Accessible.name: agentName + ", " + agentState + (unread > 0 ? ", " + unread + " unread" : "")

    TurnClock {
        id: clock
        agent: root.agentModel
    }

    background: Item {
        Rectangle {
            anchors.fill: parent
            anchors.rightMargin: root.selected ? 0 : 10
            radius: 14
            color: root.selected ? Theme.surface : (root.hovered ? Theme.deskHover : "transparent")
            border.width: root.visualFocus ? 2 : 0
            border.color: Theme.accent
        }

        Rectangle {
            visible: root.selected
            anchors.right: parent.right
            width: 20
            height: parent.height
            color: Theme.surface
        }
    }

    contentItem: RowLayout {
        spacing: 13

        Crest {
            Layout.preferredWidth: 34
            Layout.preferredHeight: 40
            name: root.agentName
            presence: root.agentState
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    text: root.agentName
                    elide: Text.ElideRight
                    color: Theme.text
                    font.pixelSize: 16
                    font.weight: Font.Bold
                }

                Text {
                    visible: root.agentState === "working"
                    text: clock.text
                    color: Theme.deskMuted
                    font.pixelSize: Theme.smallSize
                }

                Rectangle {
                    visible: root.unread > 0
                    implicitWidth: Math.max(20, count.implicitWidth + 12)
                    implicitHeight: 20
                    radius: 10
                    color: Theme.agentColor(root.agentName)

                    Text {
                        id: count
                        anchors.centerIn: parent
                        text: root.unread > 99 ? "99+" : root.unread
                        color: Theme.accentInk
                        font.pixelSize: Theme.smallSize
                        font.weight: Font.Bold
                    }
                }
            }

            Text {
                objectName: "agentActivity"
                Layout.fillWidth: true
                text: {
                    if (root.agentState === "working" && root.agentModel.lastStep.length > 0)
                        return root.agentModel.lastStep
                    return root.agentState + (root.queued > 0 ? ", " + root.queued + " waiting" : "")
                }
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Theme.deskMuted
                font.pixelSize: Theme.quietSize
            }

            Rectangle {
                visible: root.context > 0
                Layout.fillWidth: true
                Layout.topMargin: 6
                implicitHeight: 3
                radius: 1.5
                color: Theme.mix(Theme.surface, Theme.agentColor(root.agentName), 0.25)

                Rectangle {
                    width: parent.width * Math.min(1, root.context)
                    height: parent.height
                    radius: 1.5
                    color: root.context >= 0.85 ? Theme.danger : Theme.agentColor(root.agentName)
                }
            }
        }
    }
}
