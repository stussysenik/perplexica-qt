// Library view — list of past conversations.

import QtQuick
import QtQuick.Layouts

Rectangle {
    property string backendUrl: ""
    signal openChat(string id)

    color: Theme.background

    ListModel { id: chats }

    Component.onCompleted: {
        AppState.libraryChats.connect(function(list) { chats.clear(); list.forEach(function(c){ chats.append(c) }) })
        AppState.refreshLibrary()
    }

    Flickable {
        anchors.fill: parent
        contentHeight: col.height
        clip: true
        boundsMovement: Flickable.StopAtBounds

        ColumnLayout {
            id: col
            width: parent.width
            anchors.margins: 32
            spacing: 16

            Text {
                text: "📚 Library"
                color: Theme.foreground
                font.pixelSize: 24
                font.weight: Font.Bold
            }

            Repeater {
                model: chats
                delegate: Rectangle {
                    Layout.preferredHeight: 64
                    Layout.fillWidth: true
                    radius: Theme.borderRadius
                    color: Theme.surface
                    border.color: Theme.border
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16
                        spacing: 12
                        Text { text: "💬"; font.pixelSize: 16 }
                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: model.title; color: Theme.foreground; font.pixelSize: 14; font.weight: Font.Medium }
                            Text { text: model.date; color: Theme.foregroundFaint; font.pixelSize: 12 }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.openChat(model.id)
                    }
                }
            }
        }
    }
}
