import QtQuick
import QtQuick.Controls

// A menu entry that shows a check when on without Qt's automatic checked
// toggle: the state lives in a setting outside the menu, and a one-way
// binding stays intact however often the entry is clicked.
FolioMenuItem {
    id: entry

    property bool isOn: false
    signal switched()

    indicator: Glyph {
        x: entry.mirrored ? 14 : entry.width - width - 14
        anchors.verticalCenter: parent.verticalCenter
        visible: entry.isOn
        name: "check"
        size: 14
        color: theme.accent
    }

    onTriggered: entry.switched()
}
