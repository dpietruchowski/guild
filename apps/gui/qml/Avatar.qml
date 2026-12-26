import QtQuick
import "."

Rectangle {
    id: root

    property string name
    property string presence
    property color ringColor: Theme.surface

    implicitWidth: 36
    implicitHeight: 36
    radius: width / 4
    color: Theme.agentColor(name)

    Text {
        anchors.centerIn: parent
        text: Theme.displayName(root.name).charAt(0).toUpperCase()
        color: "#ffffff"
        font.pixelSize: root.width * 0.48
        font.weight: Font.DemiBold
    }

    Rectangle {
        visible: root.presence.length > 0
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: -4
        width: 13
        height: 13
        radius: 6.5
        color: root.ringColor

        Rectangle {
            anchors.centerIn: parent
            width: 9
            height: 9
            radius: 4.5
            color: root.presence === "stopped" || root.presence === "unknown" ? root.ringColor : Theme.stateColor(root.presence)
            border.width: root.presence === "stopped" || root.presence === "unknown" ? 2 : 0
            border.color: Theme.stopped
        }
    }
}
