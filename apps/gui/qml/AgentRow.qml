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

    objectName: "agentRow-" + agentName
    implicitHeight: 48
    topPadding: 0
    bottomPadding: 0
    leftPadding: 10
    rightPadding: 10
    Accessible.name: agentName + ", " + agentState + (unread > 0 ? ", " + unread + " unread" : "")

    background: Rectangle {
        radius: 8
        color: root.selected ? Theme.sidebarSelected : (root.hovered ? Theme.sidebarHover : "transparent")
        border.width: root.visualFocus ? 1 : 0
        border.color: Theme.sidebarTextStrong
    }

    contentItem: RowLayout {
        spacing: 12

        Avatar {
            Layout.preferredWidth: 30
            Layout.preferredHeight: 30
            name: root.agentName
            presence: root.agentState
            ringColor: root.selected ? Theme.sidebarSelected : (root.hovered ? Theme.sidebarHover : Theme.sidebar)
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            Text {
                Layout.fillWidth: true
                text: root.agentName
                elide: Text.ElideRight
                color: root.selected || root.unread > 0 ? Theme.sidebarTextStrong : Theme.sidebarText
                font.pixelSize: Theme.textSize
                font.weight: root.unread > 0 ? Font.Bold : Font.Normal
            }

            Text {
                Layout.fillWidth: true
                text: root.agentState + (root.queued > 0 ? " · " + root.queued + " queued" : "")
                elide: Text.ElideRight
                color: root.selected ? "#dbe2ff" : Theme.sidebarTextMuted
                font.pixelSize: Theme.smallSize
            }
        }

        Rectangle {
            visible: root.unread > 0
            implicitWidth: Math.max(20, count.implicitWidth + 12)
            implicitHeight: 20
            radius: 10
            color: "#e0455a"

            Text {
                id: count
                anchors.centerIn: parent
                text: root.unread > 99 ? "99+" : root.unread
                color: "#ffffff"
                font.pixelSize: Theme.smallSize
                font.weight: Font.Bold
            }
        }
    }
}
