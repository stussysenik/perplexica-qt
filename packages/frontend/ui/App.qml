// Main application window — shell that hosts sidebar + active view.
// State: current view (chat/discover/library/settings), theme, connection.
// The active view is swapped via a Loader keyed on AppState.currentView.

import QtQuick
import QtQuick.Layouts

Window {
    title: "Perplexica — AI Answering Engine"
    minimumWidth: 900
    minimumHeight: 600
    width: 1280
    height: 800
    visible: true
    color: Theme.background

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            Layout.preferredWidth: Theme.sidebarWidth
            Layout.fillHeight: true
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.background

            Loader {
                anchors.fill: parent
                sourceComponent: {
                    switch (AppState.currentView) {
                    case "chat": return chatView
                    case "discover": return discoverView
                    case "library": return libraryView
                    case "settings": return settingsView
                    default: return chatView
                    }
                }
            }
        }
    }

    Component {
        id: chatView
        Chat {
            backendUrl: AppState.backendUrl
            chatId: AppState.activeChatId
        }
    }
    Component {
        id: discoverView
        Discover { backendUrl: AppState.backendUrl }
    }
    Component {
        id: libraryView
        Library {
            backendUrl: AppState.backendUrl
            onOpenChat: function(id) {
                AppState.activeChatId = id
                AppState.currentView = "chat"
            }
        }
    }
    Component {
        id: settingsView
        Settings { backendUrl: AppState.backendUrl }
    }
}
