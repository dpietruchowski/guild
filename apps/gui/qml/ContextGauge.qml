import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "."

RowLayout {
    id: root

    property double tokens: 0
    property double window: 0
    property double percent: 0
    property bool compact: false

    visible: tokens > 0
    spacing: 8

    HoverHandler {
        id: hover
    }

    ToolTip.visible: hover.hovered
    ToolTip.delay: 400
    ToolTip.text: "Context used by the last call. A full one gets compacted."

    Rectangle {
        visible: root.window > 0 && !root.compact
        implicitWidth: 72
        implicitHeight: 6
        radius: 3
        color: Theme.line

        Rectangle {
            width: Math.max(parent.height, parent.width * Math.min(root.percent, 100) / 100)
            height: parent.height
            radius: 3
            color: root.percent >= 85 ? Theme.danger : (root.percent >= 65 ? Theme.warning : Theme.accent)
        }
    }

    Text {
        objectName: "contextText"
        text: Theme.formatTokens(root.tokens) + (root.window > 0 ? " / " + Theme.formatTokens(root.window) + " · " + Math.round(root.percent) + "%" : " context")
        color: Theme.textMuted
        font.pixelSize: Theme.smallSize
    }
}
