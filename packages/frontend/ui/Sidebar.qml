// Sidebar — navigation, chat history list, new chat button.

import QtQuick
import QtQuick.Layouts

Rectangle {
    color: Theme.sidebar
    border.color: Theme.border
    border.width: 1

    // Navigation items — data, not code.
    property var navItems: [
        { label: "Chat", icon: "🔍" },
        { label: "Discover", icon: "📰" },
        { label: "Library", icon: "📚" },
        { label: "Settings", icon: "⚙" }
    ]

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

        // Logo
        RowLayout {
            Layout.preferredHeight: 48
            Text {
                text: "◆ Perplexica"
                color: Theme.foreground
                font.pixelSize: 18
                font.weight: Font.Bold
            }
        }

        // New chat button
        Rectangle {
            Layout.preferredHeight: 40
            Layout.fillWidth: true
            radius: Theme.borderRadius
            color: Theme.surface
            border.color: Theme.borderStrong
            border.width: 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                spacing: 8
                Text { text: "+"; color: Theme.foreground; font.pixelSize: 18 }
                Text { text: "New Chat"; color: Theme.foreground; font.pixelSize: 14 }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    AppState.activeChatId = ""
                    AppState.currentView = "chat"
                }
            }
        }

        // Navigation
        Repeater {
            model: navItems
            delegate: Rectangle {
                Layout.preferredHeight: 40
                Layout.fillWidth: true
                radius: Theme.borderRadius
                color: AppState.currentView === modelData.label.toLowerCase()
                       ? Theme.accent : "transparent"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10
                    Text {
                        text: modelData.icon
                        color: AppState.currentView === modelData.label.toLowerCase()
                               ? Theme.accentForeground : Theme.foregroundMuted
                        font.pixelSize: 16
                    }
                    Text {
                        text: modelData.label
                        color: AppState.currentView === modelData.label.toLowerCase()
                               ? Theme.accentForeground : Theme.foreground
                        font.pixelSize: 14
                        font.weight: AppState.currentView === modelData.label.toLowerCase()
                                     ? Font.DemiBold : Font.Normal
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: AppState.currentView = modelData.label.toLowerCase()
                }
            }
        }

        Item { Layout.fillHeight: true }   // spacer

        // Connection indicator
        RowLayout {
            anchors.leftMargin: 12
            spacing: 8
            Rectangle {
                width: 8; height: 8; radius: 4
                color: AppState.connected ? Theme.success : Theme.error
            }
            Text {
                text: AppState.connected ? "Connected" : "Offline"
                color: Theme.foregroundFaint
                font.pixelSize: 12
            }
        }
    }
}
