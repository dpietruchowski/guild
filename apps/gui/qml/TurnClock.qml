import QtQuick

Timer {
    id: root

    property QtObject agent
    property double now: Date.now()
    readonly property string text: {
        const started = agent ? agent.turnStarted.getTime() : NaN
        if (isNaN(started))
            return ""
        const seconds = Math.max(0, Math.floor((now - started) / 1000))
        return seconds < 60 ? seconds + "s" : Math.floor(seconds / 60) + "m " + seconds % 60 + "s"
    }

    interval: 1000
    repeat: true
    triggeredOnStart: true
    running: agent ? agent.state === "working" : false
    onTriggered: now = Date.now()
}
