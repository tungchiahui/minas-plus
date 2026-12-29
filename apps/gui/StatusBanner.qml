import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import MiNAS

Pane {
    id: banner

    property bool error: false
    property string message

    implicitHeight: messageLabel.implicitHeight + 28
    padding: 14

    background: Rectangle {
        radius: AppTheme.cardRadius
        color: banner.error ? AppTheme.errorBackground : AppTheme.infoBackground
        border.color: banner.error ? AppTheme.errorBorder : AppTheme.infoBorder
        border.width: 1
    }

    contentItem: RowLayout {
        spacing: 10

        Label {
            Layout.alignment: Qt.AlignTop
            color: banner.error ? AppTheme.errorText : AppTheme.infoText
            font.pixelSize: 17
            font.weight: Font.Bold
            text: banner.error ? qsTr("!") : qsTr("i")
        }

        Label {
            id: messageLabel

            Layout.fillWidth: true
            color: banner.error ? AppTheme.errorText : AppTheme.infoText
            font.pixelSize: 14
            text: banner.message
            wrapMode: Text.Wrap
        }
    }
}
