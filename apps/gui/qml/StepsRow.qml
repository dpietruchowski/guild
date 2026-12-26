import QtQuick
import "."

Column {
    id: root

    property var steps: []
    property bool expanded: false
    readonly property int count: steps ? steps.length : 0

    spacing: 2

    Item {
        width: parent.width
        height: 22

        Text {
            objectName: "stepsSummary"
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width
            text: {
                if (root.count < 2)
                    return root.count === 1 ? root.steps[0] : ""
                return root.expanded ? "▾ " + root.count + " steps" : "▸ " + root.count + " steps · " + root.steps[root.count - 1]
            }
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: area.containsMouse ? Theme.text : Theme.textMuted
            font.pixelSize: Theme.quietSize
        }

        MouseArea {
            id: area
            anchors.fill: parent
            enabled: root.count > 1
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.expanded = !root.expanded
        }
    }

    Repeater {
        model: root.expanded ? root.steps : []

        Text {
            required property string modelData

            x: 16
            width: root.width - x
            text: modelData
            textFormat: Text.PlainText
            wrapMode: Text.WrapAnywhere
            color: Theme.textMuted
            font.family: Theme.monospace
            font.pixelSize: Theme.smallSize
        }
    }
}
