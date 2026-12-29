# 开发进度

## Linux 发行策略

- 已决定 Linux 桌面版以 Flatpak 为主发行格式，采用经验证的 Qt 6 runtime/SDK，不依赖宿主发行版的 Qt 版本。
- 目前还没有 Flatpak manifest 或 Flathub 提交。打包阶段需先验收持久目录授权、NAS 网络权限、GUI/CLI/Daemon IPC、Secret Service、许可证和 AppStream 元数据；通过后再声明支持的宿主发行版。

## V0.0.2：只读 SMB 技术验证

- 接力分支为 `fix/v0.0.2-smb-fixture`，基于 `feat/v0.0.2-smb-validation`。交接排查记录在 `33f9af8`；`main` 当时仍是 `24d8e7d`，不是本轮开发基线。开始工作前先 `git fetch origin`、核对分支和未提交改动。
- SMB 保持在独立测试目标中，三种产品入口均未接入协议。实现范围见 [README](../README.md)，协议、故障、许可证和后续存储抽象建议见 [SMB 技术验证](smb_validation.md)。

## Windows 夹具回归

- [修复前的 CI](https://github.com/tungchiahui/minas-plus/actions/runs/52491715320) 六个作业通过。`smb-windows` 中 `denied`、`disconnect`、`timeout`、`cancel`、`early_eof`、`mismatch` 的探针结果符合预期，但 `TemporaryDirectory` 清理时遇到 `WinError 32`。Impacket 的 `removeConnection()` 丢弃连接记录，却未关闭 `OpenedFiles` 中遗留的本地描述符；仅等待线程退出不能解决。
- 修复后每个场景由子进程托管服务端，父进程确认退出后核对并清理临时共享。可通信的异常路径增加显式关闭与回归断言；断线及超时保留原始结果。Linux 能删除已打开文件，不能代替 Windows 的回归结果。
- 自动化验收通过：包含修复 `0a8898f` 的提交 `61f0ad8` 对应的 [GitHub Actions](https://github.com/tungchiahui/minas-plus/actions/runs/52509784024) 七个作业全部通过。Windows Server 2022 和 Debian trixie 的 `smb` 各通过 10 项（9 个 SMB 场景和 1 个核心测试），原先失败的六项均通过。Ubuntu 24.04 的 `debug`、`release`、`headless`、`core`，以及 Windows 的 `release`、`headless` 均无回归。复现步骤见[开发指南](development.md)。

本阶段未接触真实设备数据。CI 不代替 Windows 11、Fedora KDE 原生 Wayland 或真实 NAS 的实机验收。合入 `main` 不代表正式发布，进入 V0.1 由维护者确认。

## V0.1：GUI 主题和导航（基础框架完成）

- 已直接合入 `main`：`a098f72` 为 GUI 基础框架，`00fe29f` 修复 Ubuntu CI 缺少 Qt Quick Layouts 模块的问题。
- 当前先建立 Qt Quick/QML 界面壳：统一主题、侧边导航、概览/设备/同步任务空状态、状态提示、关于对话框和 `Ctrl+1` 至 `Ctrl+3` 页面快捷键。
- 本阶段仍不接入设备、网络、凭据、IPC 或文件操作；页面中的设备数和同步任务数是明确的空状态，不代表后端能力已经实现。
- GitHub Actions [运行 52526178200](https://github.com/tungchiahui/minas-plus/actions/runs/52526178200) 的 Debug、Release、Windows、headless、core、SMB Linux 和 SMB Windows 全部通过。
- CI 使用离屏软件渲染；Windows 11 原生窗口、Fedora KDE 原生 Wayland、硬件渲染和真实多屏缩放仍需后续实机验收。

## V0.2：设备和凭据（基础交付完成）

- 核心新增 `Device`、`Account`、`Endpoint` 和 `Share` 实体，使用稳定 ID 分离设备、账号、访问端点和共享；账号只持有不透明 `credential_ref`。
- `minas_storage` 提供 SQLite 元数据仓储和版本迁移、QSettings 偏好，以及 Windows Credential Manager/Linux Secret Service 适配器。安全存储不可用时直接失败，禁止写入明文凭据文件。
- 设备页已可保存设备名称、SMB 地址和账号元数据；凭据仅交给系统安全存储，安全存储不可用时显示错误并拒绝保存。当前仍不测试连接、不接入 NAS、不启动网络或同步任务；验证使用临时目录和合成数据。
- 提交 `26f931f` 对应的 CI 中，Windows/Linux Debug、Release、headless、core 和 SMB 作业通过，包含格式及 clang-tidy 检查。设备连接和共享发现不属于本阶段交付。

## V0.3：本地 IPC（进行中）

- 新增 `minas_ipc`：限长换行 JSON-RPC 2.0 帧、当前用户权限的 `QLocalServer`、协议版本协商和连接状态查询。
- Daemon 提供 `system.hello` 与 `system.status`；CLI 的 `--daemon-status` 可查询运行版本和协议版本。GUI 异步显示 Daemon 状态，并在本地 socket 断开后重连。
- `ipc.local_rpc` 使用随机本地 socket 和合成数据，覆盖帧上限、版本不兼容、协商前调用拒绝及重连后重新协商。
- 当前业务设备目录尚由 GUI 本地管理；后续 V0.3 工作将把设备元数据写入移到 Daemon，并继续验证关闭 GUI 后后台服务独立运行。此阶段不接入 NAS 网络或文件任务。
