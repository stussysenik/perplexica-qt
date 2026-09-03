// Chat view — the main interaction surface.
// Composes: message history (MessageBox list) + input (MessageInput).
// Owns the message list model and wires it to the BackendClient SSE signals.

import QtQuick
import QtQuick.Layouts

Rectangle {
    property string backendUrl: ""
    property string chatId: ""

    color: Theme.background

    // Message model — each entry: { role, content, streaming, sources: [] }
    ListModel { id: messages }

    // Track the assistant row currently receiving a stream.
    property int streamingIndex: -1

    Component.onCompleted: {
        AppState.delta.connect(onDelta)
        AppState.done.connect(onDone)
        AppState.sources.connect(onSources)
    }
    Component.onDestruction: {
        AppState.delta.disconnect(onDelta)
        AppState.done.disconnect(onDone)
        AppState.sources.disconnect(onSources)
    }

    function onDelta(text) {
        if (streamingIndex < 0) {
            streamingIndex = messages.count
            messages.append({ role: "assistant", content: "", streaming: true, sources: [] })
        }
        messages.setProperty(streamingIndex, "content",
                             messages.get(streamingIndex).content + text)
    }

    function onDone() {
        if (streamingIndex >= 0) {
            messages.setProperty(streamingIndex, "streaming", false)
            streamingIndex = -1
        }
    }

    function onSources(srcs) {
        if (streamingIndex >= 0) {
            messages.setProperty(streamingIndex, "sources", srcs)
        }
    }

    function send(text) {
        messages.append({ role: "human", content: text, streaming: false, sources: [] })
        AppState.sendMessage(text)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Scrollable message area
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.background

            // Empty state
            ColumnLayout {
                anchors.centerIn: parent
                spacing: 24
                visible: messages.count === 0

                Text {
                    text: "What do you want to know?"
                    color: Theme.foreground
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    Layout.alignment: Qt.AlignHCenter
                }
                Text {
                    text: "Ask anything. Perplexica searches the web and synthesizes "
                          + "an answer with cited sources."
                    color: Theme.foregroundMuted
                    font.pixelSize: 15
                    wrapMode: Text.WrapAnywhere
                    Layout.alignment: Qt.AlignHCenter
                    Layout.maximumWidth: 520
                }

                // Suggestion chips
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 12
                    Repeater {
                        model: ["What's trending today?", "Explain quantum computing", "Latest AI news"]
                        delegate: Rectangle {
                            height: 36; radius: 18
                            color: Theme.surface
                            border.color: Theme.border
                            border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: modelData
                                color: Theme.foreground
                                font.pixelSize: 13
                                leftPadding: 16; rightPadding: 16
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: AppState.currentView = "discover"
                            }
                        }
                    }
                }
            }

            // Message list
            Flickable {
                id: flick
                anchors.fill: parent
                contentHeight: msgColumn.height
                clip: true
                boundsMovement: Flickable.StopAtBounds

                ColumnLayout {
                    id: msgColumn
                    width: parent.width
                    anchors.margins: 24
                    spacing: 24

                    Repeater {
                        model: messages
                        delegate: MessageBox {
                            Layout.fillWidth: true
                            role: model.role
                            content: model.content
                            streaming: model.streaming
                            sources: model.sources
                        }
                    }
                }
            }
        }

        // Input area
        MessageInput {
            Layout.fillWidth: true
            onSend: function(text) { root.send(text) }
        }
    }
}
