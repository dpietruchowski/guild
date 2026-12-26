import QtQuick
import QtQuick.Window
import "."

Item {
    id: root

    property string name
    property string presence
    readonly property bool away: presence === "stopped" || presence === "unknown"

    implicitWidth: 34
    implicitHeight: width * 1.16

    SequentialAnimation {
        running: root.presence === "working" && root.visible
        loops: Animation.Infinite
        alwaysRunToEnd: true

        NumberAnimation {
            target: canvas
            property: "opacity"
            to: 0.55
            duration: 900
            easing.type: Easing.InOutSine
        }

        NumberAnimation {
            target: canvas
            property: "opacity"
            to: 1
            duration: 900
            easing.type: Easing.InOutSine
        }
    }

    Canvas {
        id: canvas

        readonly property color base: root.away ? Theme.mix(Theme.agentColor(root.name), Theme.surface, 0.45) : Theme.agentColor(root.name)
        readonly property color charge: Theme.mix(base, Theme.surface, 0.62)
        readonly property int pattern: Theme.crestPattern(root.name)

        width: root.width * Screen.devicePixelRatio
        height: root.height * Screen.devicePixelRatio
        scale: 1 / Screen.devicePixelRatio
        transformOrigin: Item.TopLeft
        onBaseChanged: requestPaint()
        onChargeChanged: requestPaint()
        onPatternChanged: requestPaint()

        function polygon(context, points) {
            context.beginPath()
            context.moveTo(points[0] * width, points[1] * height)
            for (let i = 2; i < points.length; i += 2)
                context.lineTo(points[i] * width, points[i + 1] * height)
            context.closePath()
            context.fill()
        }

        onPaint: {
            const context = getContext("2d")
            const w = width
            const h = height
            const corner = w * 0.16
            context.reset()
            context.beginPath()
            context.moveTo(corner, 0)
            context.lineTo(w - corner, 0)
            context.quadraticCurveTo(w, 0, w, corner)
            context.lineTo(w, h * 0.5)
            context.bezierCurveTo(w, h * 0.78, w * 0.7, h * 0.93, w * 0.5, h)
            context.bezierCurveTo(w * 0.3, h * 0.93, 0, h * 0.78, 0, h * 0.5)
            context.lineTo(0, corner)
            context.quadraticCurveTo(0, 0, corner, 0)
            context.closePath()
            context.clip()
            context.fillStyle = base
            context.fillRect(0, 0, w, h)
            context.fillStyle = charge

            const shapes = [
                [[0.5, 0, 1, 0, 1, 1, 0.5, 1]],
                [[0, 0.62, 0.5, 0.3, 1, 0.62, 1, 0.86, 0.5, 0.54, 0, 0.86]],
                [[0, 0, 0.3, 0, 1, 0.7, 1, 1, 0.7, 0.96, 0, 0.27]],
                [[0.5, 0, 1, 0, 1, 0.47, 0.5, 0.47], [0, 0.47, 0.5, 0.47, 0.5, 1, 0, 1]],
                [[0.38, 0, 0.62, 0, 0.62, 1, 0.38, 1], [0, 0.32, 1, 0.32, 1, 0.53, 0, 0.53]],
                [[0.12, 0, 0.88, 0, 0.5, 0.8]],
                [[0, 0.33, 1, 0.33, 1, 0.62, 0, 0.62]],
                [[0.5, 0.17, 0.8, 0.46, 0.5, 0.75, 0.2, 0.46]]
            ]
            for (const shape of shapes[pattern % shapes.length])
                polygon(context, shape)
        }
    }
}
