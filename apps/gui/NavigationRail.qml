import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import MiNAS

Pane {
    id: rail

    property int currentIndex: 0
    signal aboutRequested

    padding: 20

    background: Rectangle {
        color: AppTheme.sidebarBackground
        border.color: AppTheme.border
        border.width: 1
    }

    property var destinations: [
        { label: qsTr("概览"), glyph: qsTr("⌂") },
        { label: qsTr("设备"), glyph: qsTr("▣") },
        { label: qsTr("同步任务"), glyph: qsTr("↔") }
    ]

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        Label {
            Layout.fillWidth: true
            color: AppTheme.text
            font.pixelSize: 21
            font.weight: Font.Bold
            text: qsTr("MiNAS Plus")
        }

        Label {
            Layout.fillWidth: true
            color: AppTheme.textSubtle
            font.pixelSize: 12
            text: qsTr("桌面客户端")
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: AppTheme.border
        }

        Repeater {
            model: rail.destinations

            delegate: Button {
                id: navigationButton

                required property int index
                required property var modelData

                Layout.fillWidth: true
                implicitHeight: 48
                checkable: true
                checked: navigationButton.index === rail.currentIndex
                focusPolicy: Qt.TabFocus
                text: navigationButton.modelData.label

                contentItem: RowLayout {
                    spacing: 12

                    Label {
                        Layout.preferredWidth: 22
                        color: navigationButton.checked ? AppTheme.primary : AppTheme.textMuted
                        font.pixelSize: 20
                        horizontalAlignment: Text.AlignHCenter
                        text: navigationButton.modelData.glyph
                    }

                    Label {
                        Layout.fillWidth: true
                        color: navigationButton.checked ? AppTheme.primary : AppTheme.text
                        font.pixelSize: 15
                        font.weight: navigationButton.checked ? Font.DemiBold : Font.Normal
                        text: navigationButton.text
                    }
                }

                background: Rectangle {
                    radius: 10
                    color: navigationButton.checked
                        ? "#d9e9ff"
                        : navigationButton.hovered || navigationButton.visualFocus
                            ? "#e5efff"
                            : "transparent"
                    border.color: navigationButton.visualFocus ? AppTheme.infoBorder : "transparent"
                    border.width: navigationButton.visualFocus ? 2 : 0
                }

                onClicked: rail.currentIndex = navigationButton.index
            }
        }

        Item { Layout.fillHeight: true }

        Button {
            id: aboutButton

            Layout.fillWidth: true
            implicitHeight: 44
            focusPolicy: Qt.TabFocus
            text: qsTr("关于 MiNAS Plus")

            contentItem: Label {
                color: AppTheme.textMuted
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                text: aboutButton.text
            }

            background: Rectangle {
                radius: 10
                color: aboutButton.hovered || aboutButton.visualFocus ? "#e5efff" : "transparent"
                border.color: aboutButton.visualFocus ? AppTheme.infoBorder : "transparent"
                border.width: aboutButton.visualFocus ? 2 : 0
            }

            onClicked: rail.aboutRequested()
        }
    }
}
