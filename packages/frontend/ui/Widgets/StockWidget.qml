// StockWidget — displays stock price data in a chat message.

import QtQuick
import QtQuick.Layouts
import perplexica.frontend

Rectangle {
    property string symbol: "—"
    property string price: "—"
    property string change: "—"
    property bool positive: true

    height: 72
    radius: Theme.borderRadius
    color: Theme.surface
    border.color: Theme.border
    border.width: 1

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 16
        Text { text: "📈"; font.pixelSize: 24 }
        ColumnLayout {
            Text { text: symbol; color: Theme.foreground; font.pixelSize: 14; font.weight: Font.DemiBold }
            Text { text: change; color: positive ? Theme.success : Theme.error; font.pixelSize: 13 }
        }
        Item { Layout.fillWidth: true }
        Text { text: price; color: Theme.foreground; font.pixelSize: 24; font.weight: Font.Light }
    }
}
