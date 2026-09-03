// MessageInput — the composer at the bottom of the chat.
// Supports multiline text and a send button. Enter sends (shift+enter newline).

import QtQuick
import QtQuick.Layouts

Rectangle {
    signal send(string text)

    property alias text: input.text
    property bool enabled: true

    height: 80
    color: Theme.surface
    border.color: Theme.border
    border.width: 1

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // Text input area
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.borderRadius
            color: Theme.background
            border.color: Theme.borderStrong
            border.width: 1

            TextInput {
                id: input
                anchors.fill: parent
                anchors.margins: 12
                color: Theme.foreground
                font.pixelSize: 15
                wrapMode: Text.WrapAnywhere
                verticalAlignment: TextInput.AlignVCenter
                focus: true

                Text {
                    text: "Ask anything..."
                    color: Theme.foregroundFaint
                    visible: input.text.length === 0
                    font.pixelSize: 15
                }

                Keys.onPressed: function(event) {
                    if (event.key === Qt.Key_Return && !event.modifiers) {
                        if (input.text.length > 0) {
                            root.send(input.text)
                            input.text = ""
                        }
                        event.accepted = true
                    }
                }
            }
        }

        // Send button
        Rectangle {
            width: 40; height: 40; radius: 20
            color: (input.text.length > 0 && root.enabled) ? Theme.accent : Theme.border

            Text {
                anchors.centerIn: parent
                text: "↑"
                color: (input.text.length > 0 && root.enabled)
                       ? Theme.accentForeground : Theme.foregroundFaint
                font.pixelSize: 18
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    if (input.text.length > 0 && root.enabled) {
                        root.send(input.text)
                        input.text = ""
                    }
                }
            }
        }
    }
}
