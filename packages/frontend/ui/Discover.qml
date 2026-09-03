// Discover view — trending news cards fetched from the backend.

import QtQuick
import QtQuick.Layouts

Rectangle {
    property string backendUrl: ""

    color: Theme.background

    ListModel { id: items }

    Component.onCompleted: {
        AppState.discoverItems.connect(function(list) { items.clear(); list.forEach(function(i){ items.append(i) }) })
        AppState.refreshDiscover()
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

            RowLayout {
                Text {
                    text: "📰 Discover"
                    color: Theme.foreground
                    font.pixelSize: 24
                    font.weight: Font.Bold
                }
            }

            Text {
                text: "Loading..."
                color: Theme.foregroundMuted
                font.pixelSize: 15
                visible: items.count === 0
            }

            Repeater {
                model: items
                delegate: Rectangle {
                    Layout.preferredHeight: 100
                    Layout.fillWidth: true
                    radius: Theme.borderRadius
                    color: Theme.surface
                    border.color: Theme.border
                    border.width: 1

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8
                        Text {
                            text: model.title
                            color: Theme.foreground
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                            wrapMode: Text.WrapAnywhere
                            Layout.fillWidth: true
                        }
                        Text {
                            text: model.snippet
                            color: Theme.foregroundMuted
                            font.pixelSize: 13
                            wrapMode: Text.WrapAnywhere
                            Layout.fillWidth: true
                        }
                        Text {
                            text: model.url
                            color: Theme.foregroundFaint
                            font.pixelSize: 11
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: console.log("open: " + model.title)
                    }
                }
            }
        }
    }
}
