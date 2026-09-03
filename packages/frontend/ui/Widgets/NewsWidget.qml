// NewsWidget — displays a news headline in a chat message.

import QtQuick
import QtQuick.Layouts
import perplexica.frontend

Rectangle {
    property string headline: "—"
    property string source: "—"
    property string time: "—"

    color: Theme.surface
    radius: Theme.borderRadius
    border.color: Theme.border
    border.width: 1
    height: childrenRect.height

    RowLayout {
        width: parent.width
        anchors.margins: 16
        spacing: 12
        Text { text: "📰"; font.pixelSize: 20 }
        ColumnLayout {
            Layout.fillWidth: true
            Text {
                text: headline
                color: Theme.foreground
                font.pixelSize: 14
                font.weight: Font.Medium
                wrapMode: Text.WrapAnywhere
                Layout.fillWidth: true
            }
            RowLayout {
                spacing: 8
                Text { text: source; color: Theme.accent; font.pixelSize: 12 }
                Text { text: "•"; color: Theme.foregroundFaint; font.pixelSize: 12 }
                Text { text: time; color: Theme.foregroundFaint; font.pixelSize: 12 }
            }
        }
    }
}
