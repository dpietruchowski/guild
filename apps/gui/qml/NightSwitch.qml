import QtQuick
import QtQuick.Controls
import "."

AbstractButton {
    id: root

    property bool dark: false
    readonly property color ink: hovered || visualFocus ? Theme.deskInk : Theme.deskMuted

    implicitWidth: 32
    implicitHeight: 32
    focusPolicy: Qt.TabFocus
    Accessible.name: dark ? "Switch to day mode" : "Switch to night mode"

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }

    contentItem: Item {
        Rectangle {
            visible: !root.dark
            anchors.centerIn: parent
            width: 16
            height: 16
            radius: 8
            color: root.ink

            Rectangle {
                x: 5
                y: -3
                width: 14
                height: 14
                radius: 7
                color: Theme.desk
            }
        }

        Rectangle {
            visible: root.dark
            anchors.centerIn: parent
            width: 9
            height: 9
            radius: 4.5
            color: root.ink
        }

        Repeater {
            model: root.dark ? 8 : 0

            Item {
                required property int index

                anchors.centerIn: parent
                rotation: index * 45

                Rectangle {
                    x: -1
                    y: -10
                    width: 2
                    height: 3
                    radius: 1
                    color: root.ink
                    antialiasing: true
                }
            }
        }
    }
}
