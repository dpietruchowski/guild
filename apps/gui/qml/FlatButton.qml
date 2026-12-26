import QtQuick
import QtQuick.Controls
import "."

Button {
    id: root

    property bool primary: false

    implicitHeight: 32
    leftPadding: 14
    rightPadding: 14
    font.pixelSize: 13
    font.weight: Font.DemiBold
    opacity: enabled ? 1.0 : 0.45

    contentItem: Text {
        text: root.text
        font: root.font
        color: root.primary ? Theme.accentInk : Theme.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: 9
        color: root.primary ? Qt.darker(Theme.accent, root.hovered ? 1.12 : 1.0) : (root.hovered ? Theme.hover : Theme.surface)
        border.width: root.primary && !root.visualFocus ? 0 : 1
        border.color: root.visualFocus ? Theme.text : Theme.border
    }
}
