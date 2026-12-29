import QtQuick
import QtQuick.Controls.Basic
import MiNAS

ApplicationWindow {
    id: root

    width: 800
    height: 560
    minimumWidth: 400
    minimumHeight: 460
    visible: true
    title: "MiNAS Plus"
    color: "#f5f9ff"

    AppViewModel { id: model }

    component BlueButton: Button {
        id: control

        topPadding: 12
        bottomPadding: 12
        leftPadding: 26
        rightPadding: 26
        contentItem: Text {
            text: control.text
            color: "white"
            font.pixelSize: 15
            font.weight: Font.DemiBold
            horizontalAlignment: Text.AlignHCenter
        }
        background: Rectangle {
            radius: 12
            border.width: control.visualFocus ? 3 : 0
            border.color: "#83b5ff"
            color: control.down ? "#1049b8" : control.hovered ? "#155ad6" : "#2168ed"
        }
    }

    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 520)
        spacing: 16

        StorageArt {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(parent.width, 384, root.height * 0.68)
            height: width * 0.5
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            color: "#12274b"
            font.pixelSize: 34
            font.weight: Font.Bold
            text: root.title
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            color: "#506589"
            font.pixelSize: 16
            text: qsTr("非官方小米智能存储增强客户端")
        }

        BlueButton {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("查看版本信息")
            onClicked: about.open()
        }

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            font.pixelSize: 13
            color: "#5e7090"
            text: qsTr("开发预览版 %1 · 暂不支持设备连接与文件同步").arg(model.version)
        }
    }

    Dialog {
        id: about

        anchors.centerIn: parent
        modal: true
        focus: true
        padding: 24
        width: Math.min(root.width - 40, 344)
        title: qsTr("版本信息")
        palette.windowText: "#334969"
        background: Rectangle {
            radius: 16
            color: "white"
        }
        header: null
        contentItem: Column {
            spacing: 14
            Label {
                text: root.title
                font.pixelSize: 22
                font.bold: true
                color: "#12274b"
            }
            Label { text: qsTr("应用版本  %1").arg(model.version) }
            Label { text: qsTr("Qt 运行库  %1").arg(model.qtVersion) }
            Label { text: qsTr("原创代码采用 MIT 许可证") }
            BlueButton {
                anchors.right: parent.right
                text: qsTr("关闭")
                onClicked: about.close()
            }
        }
    }
}
