# 开发进度

## V0.0.2：只读 SMB 技术验证

- 接力分支为 `fix/v0.0.2-smb-fixture`，基于 `feat/v0.0.2-smb-validation`。交接排查记录在 `33f9af8`；`main` 当时仍是 `24d8e7d`，不是本轮开发基线。开始工作前先 `git fetch origin`、核对分支和未提交改动。
- SMB 保持在独立测试目标中，三种产品入口均未接入协议。实现范围见 [README](../README.md)，协议、故障、许可证和后续存储抽象建议见 [SMB 技术验证](smb_validation.md)。

## Windows 夹具回归

- [修复前的 CI](https://github.com/tungchiahui/minas-plus/actions/runs/52491715320) 六个作业通过。`smb-windows` 中 `denied`、`disconnect`、`timeout`、`cancel`、`early_eof`、`mismatch` 的探针结果符合预期，但 `TemporaryDirectory` 清理时遇到 `WinError 32`。Impacket 的 `removeConnection()` 丢弃连接记录，却未关闭 `OpenedFiles` 中遗留的本地描述符；仅等待线程退出不能解决。
- 修复后每个场景由子进程托管服务端，父进程确认退出后核对并清理临时共享。可通信的异常路径增加显式关闭与回归断言；断线及超时保留原始结果。Linux 能删除已打开文件，不能代替 Windows 的回归结果。
- 在 [接力分支的 GitHub Actions](https://github.com/tungchiahui/minas-plus/actions/workflows/build.yml?query=branch%3Afix%2Fv0.0.2-smb-fixture) 按提交核对验收。矩阵覆盖 Ubuntu 的 GCC/Clang 完整及裁剪构建、Windows Server 2022 的 MSVC 完整及无界面构建、Debian/Windows 的独立 SMB 测试。包源和本地复现步骤见[开发指南](development.md)。

通过 CI 也不代表已完成 Windows 11、Fedora KDE 原生 Wayland 或真实 NAS 的实机验收。本阶段不接触真实设备数据，不开始 V0.1；进入下一版本由维护者确认。
