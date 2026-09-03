// MessageBox — renders a single message (human or assistant).
// Assistant messages support streaming + source citations.

import QtQuick
import QtQuick.Layouts

Rectangle {
    property string role: "assistant"
    property string content: ""
    property bool streaming: false
    property var sources: []

    color: "transparent"
    height: childrenRect.height

    RowLayout {
        width: parent.width
        spacing: 16

        // Avatar
        Rectangle {
            width: 32; height: 32; radius: 16
            color: role === "human" ? Theme.accent : Theme.surface
            Layout.alignment: Qt.AlignTop

            Text {
                anchors.centerIn: parent
                text: role === "human" ? "👤" : "◆"
                color: role === "human" ? Theme.accentForeground : Theme.accent
                font.pixelSize: 14
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 8

            // Role label
            Text {
                text: role === "human" ? "You" : "Perplexica"
                color: Theme.foregroundMuted
                font.pixelSize: 12
                font.weight: Font.DemiBold
            }

            // Content
            Text {
                text: root.content
                color: Theme.foreground
                font.pixelSize: 15
                wrapMode: Text.WrapAnywhere
                Layout.fillWidth: true
            }

            // Streaming cursor
            Text {
                text: "▌"
                color: Theme.accent
                font.pixelSize: 15
                visible: root.streaming
            }

            // Sources
            MessageSources {
                sources: root.sources
                visible: root.sources.length > 0
            }
        }
    }
}
