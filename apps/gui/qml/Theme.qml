pragma Singleton
import QtQuick

QtObject {
    readonly property color sidebar: "#1e2433"
    readonly property color sidebarHover: "#2a3246"
    readonly property color sidebarSelected: "#3b5bdb"
    readonly property color sidebarText: "#c3cad9"
    readonly property color sidebarTextStrong: "#ffffff"
    readonly property color sidebarTextMuted: "#8b94a8"

    readonly property color surface: "#ffffff"
    readonly property color hover: "#f7f8fa"
    readonly property color line: "#e3e6eb"
    readonly property color border: "#c4c9d2"
    readonly property color text: "#1d2129"
    readonly property color textMuted: "#667085"
    readonly property color accent: "#3b5bdb"
    readonly property color danger: "#c0362c"
    readonly property color dangerSurface: "#fdf0ef"
    readonly property color warning: "#b7791f"

    readonly property color working: "#f5a524"
    readonly property color idle: "#2bac76"
    readonly property color stopped: "#8b94a8"

    readonly property int textSize: 15
    readonly property int smallSize: 12
    readonly property string monospace: "monospace"

    readonly property var agentColors: [
        "#7c5cbf", "#0f8a8a", "#c2577c", "#3f7fbf",
        "#b0642c", "#4c8c4a", "#8a7a1f"
    ]

    function agentColor(name) {
        if (name === "user")
            return "#475467"
        let hash = 7
        for (let i = 0; i < name.length; ++i)
            hash = (hash * 37 + name.charCodeAt(i)) >>> 0
        return agentColors[hash % agentColors.length]
    }

    function stateColor(state) {
        if (state === "working" || state === "starting" || state === "stopping")
            return working
        return state === "idle" ? idle : stopped
    }

    function displayName(name) {
        return name === "user" ? "You" : name
    }

    function formatTokens(tokens) {
        if (tokens < 1000)
            return Math.round(tokens).toString()
        if (tokens < 1000000)
            return (tokens / 1000).toFixed(tokens < 100000 ? 1 : 0) + "k"
        return (tokens / 1000000).toFixed(tokens % 1000000 === 0 ? 0 : 1) + "M"
    }

    function formatDay(day) {
        const today = new Date()
        const yesterday = new Date()
        yesterday.setDate(today.getDate() - 1)
        if (day.toDateString() === today.toDateString())
            return "Today"
        if (day.toDateString() === yesterday.toDateString())
            return "Yesterday"
        return Qt.formatDate(day, "yyyy-MM-dd")
    }
}
