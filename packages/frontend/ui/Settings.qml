// Settings view — configure backend URL, models, API keys, SearxNG.

import QtQuick
import QtQuick.Layouts

Rectangle {
    property string backendUrl: ""

    property string searxngUrl: "http://localhost:8080"
    property string chatModel: "ollama/llama3.2"
    property string openaiKey: ""
    property string anthropicKey: ""
    property string geminiKey: ""
    property string groqKey: ""

    color: Theme.background

    Flickable {
        anchors.fill: parent
        contentHeight: col.height
        clip: true
        boundsMovement: Flickable.StopAtBounds

        ColumnLayout {
            id: col
            width: parent.width
            anchors.margins: 32
            spacing: 24

            Text {
                text: "⚙ Settings"
                color: Theme.foreground
                font.pixelSize: 24
                font.weight: Font.Bold
            }

            // Search section
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12
                Text { text: "Search"; color: Theme.foreground; font.pixelSize: 16; font.weight: Font.DemiBold }
                Field { label: "SearxNG URL"; value: searxngUrl; onValueChanged: searxngUrl = value }
            }

            // Models section
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12
                Text { text: "Models"; color: Theme.foreground; font.pixelSize: 16; font.weight: Font.DemiBold }
                Field { label: "Default Chat Model (provider/Model)"; value: chatModel; onValueChanged: chatModel = value }
            }

            // API Keys section
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 12
                Text { text: "API Keys"; color: Theme.foreground; font.pixelSize: 16; font.weight: Font.DemiBold }
                Field { label: "OpenAI API Key"; value: openaiKey; onValueChanged: openaiKey = value }
                Field { label: "Anthropic API Key"; value: anthropicKey; onValueChanged: anthropicKey = value }
                Field { label: "Gemini API Key"; value: geminiKey; onValueChanged: geminiKey = value }
                Field { label: "Groq API Key"; value: groqKey; onValueChanged: groqKey = value }
            }

            // Save button
            Rectangle {
                width: 120; height: 40
                radius: Theme.borderRadius
                color: Theme.accent
                Text {
                    anchors.centerIn: parent
                    text: "Save"
                    color: Theme.accentForeground
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: AppState.saveSettings({
                        searxngUrl: searxngUrl,
                        chatModel: chatModel,
                        openaiKey: openaiKey,
                        anthropicKey: anthropicKey,
                        geminiKey: geminiKey,
                        groqKey: groqKey
                    })
                }
            }
        }
    }
}

// Field — labelled text input used by Settings.
component Field: Rectangle {
    property string label: ""
    property string value: ""
    signal changed(string value)
    onValueChanged: changed(value)

    height: 60
    color: "transparent"

    ColumnLayout {
        anchors.fill: parent
        spacing: 4
        Text { text: label; color: Theme.foregroundMuted; font.pixelSize: 12 }
        TextInput {
            text: value
            color: Theme.foreground
            font.pixelSize: 14
            onTextChanged: value = text
        }
    }
}
