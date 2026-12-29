import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import MiNAS

Item {
    id: empty_state

    property string heading
    property string description

    implicitHeight: emptyContent.implicitHeight

    ColumnLayout {
        id: emptyContent

        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 460)
        spacing: 10

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 64
            Layout.preferredHeight: 64
            radius: width / 2
            color: AppTheme.infoBackground
            border.color: AppTheme.infoBorder
            border.width: 1

            Label {
                anchors.centerIn: parent
                color: AppTheme.primary
                font.pixelSize: 28
                font.weight: Font.DemiBold
                text: qsTr("+")
            }
        }

        Label {
            Layout.fillWidth: true
            color: AppTheme.text
            font.pixelSize: 20
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
            text: empty_state.heading
            wrapMode: Text.Wrap
        }

        Label {
            Layout.fillWidth: true
            color: AppTheme.textMuted
            font.pixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            text: empty_state.description
            wrapMode: Text.Wrap
        }
    }
}
