// MessageSources — collapsible source citations shown below assistant messages.

import QtQuick
import QtQuick.Layouts

Rectangle {
    property var sources: []
    property bool expanded: false

    color: "transparent"
    height: childrenRect.height

    ColumnLayout {
        width: parent.width
        spacing: 8

        // Toggle
        Rectangle {
            Layout.preferredHeight: 32
            Layout.fillWidth: true
            color: "transparent"

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 4
                spacing: 6
                Text { text: expanded ? "▾" : "▸"; color: Theme.foregroundMuted; font.pixelSize: 12 }
                Text { text: sources.length + " sources"; color: Theme.foregroundMuted; font.pixelSize: 13 }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: expanded = !expanded
            }
        }

        // Source cards
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6
            visible: expanded

            Repeater {
                model: sources
                delegate: Rectangle {
                    Layout.preferredHeight: 56
                    Layout.fillWidth: true
                    radius: 6
                    color: Theme.surface
                    border.color: Theme.border
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 10

                        // Index badge
                        Rectangle {
                            width: 24; height: 24; radius: 4
                            color: Theme.accent
                            Text {
                                anchors.centerIn: parent
                                text: modelData.index
                                color: Theme.accentForeground
                                font.pixelSize: 11
                                font.weight: Font.Bold
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: modelData.title
                                color: Theme.foreground
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                            Text {
                                text: modelData.url
                                color: Theme.foregroundFaint
                                font.pixelSize: 11
                                elide: Text.ElideRight
                                Layout.fillWidth: true
                            }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: console.log("open: " + modelData.url)
                    }
                }
            }
        }
    }
}
