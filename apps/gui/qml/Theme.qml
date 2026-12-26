pragma Singleton
import QtQuick

QtObject {
    property bool dark: false
    property color accent: agentColors[5]

    readonly property color desk: dark ? mix("#08090c", accent, 0.08) : mix(surface, accent, 0.2)
    readonly property color deskHover: dark ? mix("#08090c", accent, 0.15) : mix(surface, accent, 0.11)
    readonly property color deskInk: mix(text, accent, 0.45)
    readonly property color deskMuted: mix(dark ? "#a5adba" : "#4a5060", accent, 0.25)
    readonly property color bubble: mix(surface, accent, 0.12)
    readonly property color thread: mix(surface, accent, 0.35)

    readonly property color surface: dark ? "#22262f" : "#ffffff"
    readonly property color hover: dark ? "#2d323d" : "#f7f8fa"
    readonly property color line: dark ? "#383e4a" : "#e3e6eb"
    readonly property color border: dark ? "#525a6a" : "#c4c9d2"
    readonly property color text: dark ? "#e4e7ec" : "#1d2129"
    readonly property color textMuted: dark ? "#98a2b3" : "#667085"
    readonly property color danger: dark ? "#f0837a" : "#c0362c"
    readonly property color dangerSurface: dark ? "#3a2322" : "#fdf0ef"
    readonly property color dangerBorder: dark ? "#6b3a36" : "#f1c5c1"
    readonly property color warning: dark ? "#dba84a" : "#b7791f"
    readonly property color accentInk: dark ? "#14161b" : "#ffffff"
    readonly property color selection: dark ? "#3a4b78" : "#c9d5ff"

    readonly property int textSize: 15
    readonly property int quietSize: 13
    readonly property int smallSize: 12
    readonly property int columnWidth: 820
    readonly property int gutter: 24
    readonly property string monospace: "monospace"

    Behavior on accent {
        ColorAnimation {
            duration: 220
        }
    }

    readonly property var dayColors: [
        "#6a4cc0", "#8d3a90", "#0b7873", "#8f5a12", "#3a7634",
        "#3d5675", "#5b6b14", "#1f7391", "#2b5fc2"
    ]
    readonly property var agentColors: dark ? dayColors.map(color => mix(color, "#ffffff", 0.4)) : dayColors

    function mix(from, to, amount) {
        const a = Qt.color(from)
        const b = Qt.color(to)
        return Qt.rgba(a.r + (b.r - a.r) * amount, a.g + (b.g - a.g) * amount, a.b + (b.b - a.b) * amount, 1)
    }

    function hashOf(name, factor) {
        let hash = 7
        for (let i = 0; i < name.length; ++i)
            hash = (hash * factor + name.charCodeAt(i)) % 1000003
        return hash
    }

    function agentColor(name) {
        return agentColors[hashOf(name, 61) % agentColors.length]
    }

    function crestPattern(name) {
        return hashOf(name, 59)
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
