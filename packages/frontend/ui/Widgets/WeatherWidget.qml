// WeatherWidget — displays weather data in a chat message.

import QtQuick
import QtQuick.Layouts
import perplexica.frontend

Rectangle {
    property string location: "—"
    property string temperature: "—"
    property string condition: "—"
    property string icon: "🌤"

    height: 80
    radius: Theme.borderRadius
    color: Theme.surface
    border.color: Theme.border
    border.width: 1

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16
        Text { text: icon; font.pixelSize: 32 }
        ColumnLayout {
            Text { text: location; color: Theme.foreground; font.pixelSize: 14; font.weight: Font.DemiBold }
            Text { text: condition; color: Theme.foregroundMuted; font.pixelSize: 13 }
        }
        Item { Layout.fillWidth: true }
        Text { text: temperature; color: Theme.foreground; font.pixelSize: 28; font.weight: Font.Light }
    }
}
