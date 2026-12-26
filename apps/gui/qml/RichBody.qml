import QtQuick
import "."

TextEdit {
    id: root

    textFormat: TextEdit.RichText
    wrapMode: TextEdit.Wrap
    readOnly: true
    selectByMouse: true
    color: Theme.text
    selectionColor: "#c9d5ff"
    selectedTextColor: Theme.text
    font.pixelSize: Theme.textSize
    onLinkActivated: link => {
        if (link.startsWith("https://") || link.startsWith("http://"))
            Qt.openUrlExternally(link)
    }

    HoverHandler {
        cursorShape: root.hoveredLink.length > 0 ? Qt.PointingHandCursor : Qt.IBeamCursor
    }
}
