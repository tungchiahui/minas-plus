import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import MiNAS

ApplicationWindow {
    id: root

    width: 1080
    height: 720
    minimumWidth: 760
    minimumHeight: 520
    visible: true
    title: qsTr("MiNAS Plus")
    color: AppTheme.windowBackground

    AppViewModel { id: model }
    DeviceCatalogViewModel { id: deviceCatalog }

    function selectPage(index) {
        navigation.currentIndex = index
    }

    Shortcut {
        sequence: "Ctrl+1"
        onActivated: root.selectPage(0)
    }
    Shortcut {
        sequence: "Ctrl+2"
        onActivated: root.selectPage(1)
    }
    Shortcut {
        sequence: "Ctrl+3"
        onActivated: root.selectPage(2)
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        NavigationRail {
            id: navigation

            Layout.fillHeight: true
            Layout.preferredWidth: 236
            onAboutRequested: about.open()
        }

        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: 1
            color: AppTheme.border
        }

        StackLayout {
            id: pages

            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: navigation.currentIndex

            Item {
                id: overviewPage

                ScrollView {
                    id: overviewScroll

                    anchors.fill: parent
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        width: overviewScroll.availableWidth
                        spacing: 20

                        PageHeader {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            Layout.topMargin: AppTheme.contentMargin
                            heading: qsTr("概览")
                            description: qsTr("在这里查看设备与同步任务的整体状态。")
                        }

                        StatusBanner {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            message: qsTr("%1。设备与后续同步任务由独立后台服务管理。")
                                     .arg(model.daemonState)
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            columnSpacing: 16
                            rowSpacing: 16
                            columns: width < 640 ? 1 : 3

                            Repeater {
                                model: [
                                    {
                                        heading: qsTr("设备"),
                                        value: deviceCatalog.deviceCount.toString(),
                                        detail: deviceCatalog.deviceCount === 0 ? qsTr("尚未添加设备") : qsTr("已保存本地配置")
                                    },
                                    { heading: qsTr("同步任务"), value: qsTr("0"), detail: qsTr("暂无运行中的任务") },
                                    {
                                        heading: qsTr("服务状态"),
                                        value: model.daemonConnected ? qsTr("就绪") : qsTr("未连接"),
                                        detail: model.daemonConnected ? qsTr("服务版本 %1").arg(model.daemonVersion) : model.daemonState
                                    }
                                ]

                                delegate: Pane {
                                    required property var modelData

                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 118
                                    padding: 18

                                    background: Rectangle {
                                        radius: AppTheme.cardRadius
                                        color: AppTheme.surface
                                        border.color: AppTheme.border
                                        border.width: 1
                                    }

                                    ColumnLayout {
                                        anchors.fill: parent
                                        spacing: 4

                                        Label {
                                            color: AppTheme.textMuted
                                            font.pixelSize: 13
                                            text: modelData.heading
                                        }
                                        Label {
                                            color: AppTheme.text
                                            font.pixelSize: 26
                                            font.weight: Font.DemiBold
                                            text: modelData.value
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            color: AppTheme.textSubtle
                                            font.pixelSize: 12
                                            text: modelData.detail
                                            wrapMode: Text.Wrap
                                        }
                                    }
                                }
                            }
                        }

                        Pane {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            Layout.bottomMargin: AppTheme.contentMargin
                            implicitHeight: 238
                            padding: 20

                            background: Rectangle {
                                radius: AppTheme.cardRadius
                                color: AppTheme.surface
                                border.color: AppTheme.border
                                border.width: 1
                            }

                            RowLayout {
                                anchors.fill: parent
                                spacing: 24

                                StorageArt {
                                    id: overviewArt

                                    property real preferredArtWidth: Math.min(260, parent.width * 0.34)

                                    Layout.alignment: Qt.AlignVCenter
                                    Layout.preferredWidth: overviewArt.preferredArtWidth
                                    Layout.preferredHeight: overviewArt.preferredArtWidth * 0.5
                                }

                                EmptyState {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    heading: qsTr("等待第一台设备")
                                    description: qsTr("MiNAS Plus 目前处于 GUI 开发预览阶段，尚未访问网络或 NAS。")
                                }
                            }
                        }
                    }
                }
            }

            Item {
                ScrollView {
                    id: devicesScroll

                    anchors.fill: parent
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        width: devicesScroll.availableWidth
                        spacing: 20

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            Layout.topMargin: AppTheme.contentMargin
                            spacing: 16

                            PageHeader {
                                Layout.fillWidth: true
                                heading: qsTr("设备")
                                description: qsTr("管理 NAS 设备、访问端点和共享。")
                            }

                            Button {
                                Layout.alignment: Qt.AlignBottom
                                text: qsTr("添加设备")
                                onClicked: addDeviceDialog.open()
                            }
                        }

                        StatusBanner {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            visible: deviceCatalog.errorMessage.length > 0
                            error: true
                            message: deviceCatalog.errorMessage
                        }

                        StatusBanner {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            visible: deviceCatalog.errorMessage.length === 0
                            message: qsTr("设备连接尚未启用，因此本页面不会访问网络；凭据仅写入系统安全存储。")
                        }

                        Pane {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            Layout.bottomMargin: AppTheme.contentMargin
                            Layout.preferredHeight: deviceCatalog.deviceCount === 0 ? 320 : 260
                            background: Rectangle {
                                radius: AppTheme.cardRadius
                                color: AppTheme.surface
                                border.color: AppTheme.border
                                border.width: 1
                            }

                            EmptyState {
                                anchors.fill: parent
                                visible: deviceCatalog.deviceCount === 0
                                heading: qsTr("尚未添加设备")
                                description: qsTr("点击右上角“添加设备”保存第一条本地设备配置。")
                            }

                            ColumnLayout {
                                anchors.fill: parent
                                visible: deviceCatalog.deviceCount > 0
                                spacing: 12

                                Label {
                                    Layout.fillWidth: true
                                    color: AppTheme.text
                                    font.pixelSize: 18
                                    font.weight: Font.DemiBold
                                    text: qsTr("已保存设备")
                                }

                                ListView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    model: deviceCatalog.deviceNames
                                    delegate: Pane {
                                        required property string modelData

                                        width: ListView.view.width
                                        implicitHeight: 54
                                        padding: 12
                                        background: Rectangle {
                                            radius: 10
                                            color: AppTheme.surfaceMuted
                                            border.color: AppTheme.border
                                            border.width: 1
                                        }
                                        Label {
                                            anchors.verticalCenter: parent.verticalCenter
                                            color: AppTheme.text
                                            font.pixelSize: 15
                                            text: modelData
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Item {
                ScrollView {
                    id: tasksScroll

                    anchors.fill: parent
                    clip: true
                    contentWidth: availableWidth

                    ColumnLayout {
                        width: tasksScroll.availableWidth
                        spacing: 20

                        PageHeader {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            Layout.topMargin: AppTheme.contentMargin
                            heading: qsTr("同步任务")
                            description: qsTr("查看和管理文件同步任务。")
                        }

                        StatusBanner {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            message: qsTr("同步功能尚未启用。当前版本不会创建、修改或删除文件。")
                        }

                        Pane {
                            Layout.fillWidth: true
                            Layout.leftMargin: AppTheme.contentMargin
                            Layout.rightMargin: AppTheme.contentMargin
                            Layout.bottomMargin: AppTheme.contentMargin
                            Layout.preferredHeight: 320
                            background: Rectangle {
                                radius: AppTheme.cardRadius
                                color: AppTheme.surface
                                border.color: AppTheme.border
                                border.width: 1
                            }
                            EmptyState {
                                anchors.fill: parent
                                heading: qsTr("暂无同步任务")
                                description: qsTr("完成设备连接后，后续版本将在这里展示任务状态与进度。")
                            }
                        }
                    }
                }
            }
        }
    }

    Dialog {
        id: about

        anchors.centerIn: parent
        modal: true
        focus: true
        width: Math.min(root.width - 40, 380)
        title: qsTr("关于 MiNAS Plus")
        standardButtons: Dialog.Close
        palette.windowText: AppTheme.text

        background: Rectangle {
            radius: AppTheme.cardRadius
            color: AppTheme.surface
            border.color: AppTheme.border
            border.width: 1
        }

        contentItem: ColumnLayout {
            spacing: 12

            Label {
                Layout.fillWidth: true
                color: AppTheme.text
                font.pixelSize: 22
                font.weight: Font.DemiBold
                text: qsTr("MiNAS Plus")
            }
            Label {
                Layout.fillWidth: true
                color: AppTheme.textMuted
                text: qsTr("非官方小米智能存储增强客户端")
                wrapMode: Text.Wrap
            }
            Label { text: qsTr("应用版本  %1").arg(model.version) }
            Label { text: qsTr("Qt 运行库  %1").arg(model.qtVersion) }
            Label {
                Layout.fillWidth: true
                color: AppTheme.textSubtle
                text: qsTr("原创代码采用 MIT 许可证")
                wrapMode: Text.Wrap
            }
        }
    }

    Dialog {
        id: addDeviceDialog

        anchors.centerIn: parent
        modal: true
        focus: true
        width: Math.min(root.width - 40, 460)
        title: qsTr("添加设备")
        palette.windowText: AppTheme.text

        background: Rectangle {
            radius: AppTheme.cardRadius
            color: AppTheme.surface
            border.color: AppTheme.border
            border.width: 1
        }

        contentItem: ColumnLayout {
            spacing: 12

            Label {
                Layout.fillWidth: true
                color: AppTheme.textMuted
                text: qsTr("仅保存本地配置，不会测试连接或访问 NAS。")
                wrapMode: Text.Wrap
            }
            TextField {
                id: deviceNameField

                Layout.fillWidth: true
                focus: true
                placeholderText: qsTr("设备名称")
            }
            TextField {
                id: deviceHostField

                Layout.fillWidth: true
                placeholderText: qsTr("SMB 地址，例如 nas.local")
            }
            TextField {
                id: deviceUsernameField

                Layout.fillWidth: true
                placeholderText: qsTr("账号")
            }
            TextField {
                id: deviceSecretField

                Layout.fillWidth: true
                echoMode: TextInput.Password
                placeholderText: qsTr("凭据（只写入系统安全存储）")
            }
        }

        footer: RowLayout {
            spacing: 10

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("取消")
                onClicked: addDeviceDialog.close()
            }
            Button {
                text: qsTr("保存")
                onClicked: {
                    if (deviceCatalog.add_device({
                            "display_name": deviceNameField.text,
                            "host": deviceHostField.text,
                            "username": deviceUsernameField.text,
                            "secret": deviceSecretField.text
                        })) {
                        deviceNameField.clear()
                        deviceHostField.clear()
                        deviceUsernameField.clear()
                        deviceSecretField.clear()
                        addDeviceDialog.close()
                    }
                }
            }
        }
    }
}
