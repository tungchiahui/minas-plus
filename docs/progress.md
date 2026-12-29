# 开发进度

## V0.0.2：只读 SMB 技术验证

- 接力分支为 `fix/v0.0.2-smb-fixture`，基于 `feat/v0.0.2-smb-validation`。交接排查记录在 `33f9af8`；`main` 当时仍是 `24d8e7d`，不是本轮开发基线。开始工作前先 `git fetch origin`、核对分支和未提交改动。
- SMB 保持在独立测试目标中，三种产品入口均未接入协议。实现范围见 [README](../README.md)，协议、故障、许可证和后续存储抽象建议见 [SMB 技术验证](smb_validation.md)。

## Windows 夹具回归

- [修复前的 CI](https://github.com/tungchiahui/minas-plus/actions/runs/52491715320) 六个作业通过。`smb-windows` 中 `denied`、`disconnect`、`timeout`、`cancel`、`early_eof`、`mismatch` 的探针结果符合预期，但 `TemporaryDirectory` 清理时遇到 `WinError 32`。Impacket 的 `removeConnection()` 丢弃连接记录，却未关闭 `OpenedFiles` 中遗留的本地描述符；仅等待线程退出不能解决。
- 修复后每个场景由子进程托管服务端，父进程确认退出后核对并清理临时共享。可通信的异常路径增加显式关闭与回归断言；断线及超时保留原始结果。Linux 能删除已打开文件，不能代替 Windows 的回归结果。
- 自动化验收通过：包含修复 `0a8898f` 的提交 `61f0ad8` 对应的 [GitHub Actions](https://github.com/tungchiahui/minas-plus/actions/runs/52509784024) 七个作业全部通过。Windows Server 2022 和 Debian trixie 的 `smb` 各通过 10 项（9 个 SMB 场景和 1 个核心测试），原先失败的六项均通过。Ubuntu 24.04 的 `debug`、`release`、`headless`、`core`，以及 Windows 的 `release`、`headless` 均无回归。复现步骤见[开发指南](development.md)。

本阶段未接触真实设备数据。CI 不代替 Windows 11、Fedora KDE 原生 Wayland 或真实 NAS 的实机验收。V0.0.2 未合并 `main`、未发布，进入 V0.1 由维护者确认。
