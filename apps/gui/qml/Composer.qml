import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "."

Column {
    id: root

    property QtObject agent
    property double now: Date.now()
    readonly property bool working: agent ? agent.state === "working" : false

    signal sent()

    function submit() {
        if (agent && agent.send(input.text)) {
            input.clear()
            sent()
        }
    }

    function elapsed() {
        const started = agent ? agent.turnStarted.getTime() : NaN
        const seconds = Math.max(0, Math.floor((now - started) / 1000))
        if (isNaN(seconds))
            return ""
        return seconds < 60 ? seconds + "s" : Math.floor(seconds / 60) + "m " + seconds % 60 + "s"
    }

    onAgentChanged: {
        input.text = agent ? agent.draft : ""
        input.cursorPosition = input.length
        input.forceActiveFocus()
    }

    readonly property real columnWidth: Math.min(width - 40, Theme.columnWidth)

    leftPadding: (width - columnWidth) / 2
    rightPadding: leftPadding
    spacing: 6

    Timer {
        interval: 1000
        repeat: true
        triggeredOnStart: true
        running: root.working
        onTriggered: root.now = Date.now()
    }

    Rectangle {
        visible: root.agent ? root.agent.error.length > 0 : false
        width: root.columnWidth
        height: errorRow.implicitHeight + 16
        radius: 8
        color: Theme.dangerSurface
        border.color: "#f1c5c1"

        RowLayout {
            id: errorRow
            anchors.fill: parent
            anchors.margins: 8
            anchors.leftMargin: 12

            Text {
                objectName: "errorText"
                Layout.fillWidth: true
                text: root.agent ? root.agent.error : ""
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                color: Theme.danger
                font.pixelSize: 13
            }

            FlatButton {
                objectName: "dismissError"
                text: "Dismiss"
                onClicked: root.agent.dismissError()
            }
        }
    }

    Rectangle {
        width: root.columnWidth
        height: box.implicitHeight + 16
        radius: 10
        color: Theme.surface
        border.width: 1
        border.color: input.activeFocus ? Theme.textMuted : Theme.border

        RowLayout {
            id: box
            anchors.fill: parent
            anchors.margins: 8
            spacing: 8

            ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(180, Math.max(36, input.implicitHeight))

                TextArea {
                    id: input
                    objectName: "messageInput"
                    placeholderText: root.agent ? "Message " + root.agent.name : ""
                    placeholderTextColor: Theme.textMuted
                    color: Theme.text
                    font.pixelSize: Theme.textSize
                    wrapMode: TextArea.Wrap
                    textFormat: TextEdit.PlainText
                    selectByMouse: true
                    background: null
                    onTextChanged: if (root.agent) root.agent.draft = text

                    Keys.onPressed: event => {
                        const enter = event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                        if (enter && !(event.modifiers & Qt.ShiftModifier)) {
                            event.accepted = true
                            root.submit()
                        }
                    }
                }
            }

            FlatButton {
                objectName: "sendButton"
                Layout.alignment: Qt.AlignBottom
                text: "Send"
                primary: true
                enabled: input.text.trim().length > 0
                onClicked: root.submit()
            }
        }
    }

    Text {
        objectName: "activityText"
        width: root.columnWidth
        height: 22
        text: root.working ? root.agent.name + " is working · " + root.elapsed() + (root.agent.lastStep.length > 0 ? " · " + root.agent.lastStep : "") : ""
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: Theme.textMuted
        font.pixelSize: Theme.smallSize
    }
}
