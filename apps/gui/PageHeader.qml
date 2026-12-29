import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import MiNAS

ColumnLayout {
    id: header

    property string heading
    property string description

    spacing: 6

    Label {
        Layout.fillWidth: true
        color: AppTheme.text
        font.pixelSize: 30
        font.weight: Font.DemiBold
        text: header.heading
        wrapMode: Text.Wrap
    }

    Label {
        Layout.fillWidth: true
        color: AppTheme.textMuted
        font.pixelSize: 15
        text: header.description
        wrapMode: Text.Wrap
    }
}
