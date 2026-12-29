# V0.0.2 开发交接

## 当前停点

- 从 `origin/feat/v0.0.2-smb-validation` 的 `6051e5a` 继续，接手分支为 `fix/v0.0.2-smb-fixture`。`main` 仍在 `24d8e7d`，不是本轮开发基线。
- 本轮只完成排查和交接记录，未修改实现、测试或 CI。V0.0.2 仍在开发；SMB 仅在可选回环测试中使用，三个产品入口未接入 SMB。

## 已核实

- 基线 [GitHub Actions](https://github.com/tungchiahui/minas-plus/actions/runs/52431046345) 七个作业中六个通过。`smb-windows` 已配置和编译成功，但 CTest 的 `denied`、`disconnect`、`timeout`、`cancel`、`early_eof`、`mismatch` 六项失败。六项均输出预期的探针结果和读取次数，最终失败于 `TemporaryDirectory` 删除样本文件时的 `PermissionError: [WinError 32]`。
- [C++ 探针](../tests/smb/probe.cpp)仅在完整读取时发 `smb2_close`。[Impacket 0.13.0](https://github.com/fortra/impacket/blob/impacket_0_13_0/impacket/smbserver.py) 的连接处理器退出时通过 `removeConnection()` 删除连接状态，却没有关闭 `OpenedFiles` 中的本地文件描述符。这解释了异常路径下即便连接已退出，服务端进程仍可能持有样本文件：等待线程退出本身不能补上文件关闭。需用 Windows 回归验证修复，不能以 Linux 能删除仍打开的文件作为依据。
- 本机 Fedora 45 x86_64、GCC 16.2.1、CMake 4.3.0、Ninja 1.13.2：`cmake --preset core && cmake --build --preset core && ctest --preset core` 通过（1/1）。`cmake --preset headless` 因缺少 Qt 6 开发配置而失败；本轮未运行本地 SMB、GUI 或 Windows 测试，也未接触真实 NAS。

## 下一台机器的起点

1. 先读 [AGENTS.md](../AGENTS.md) 与[开发指南](development.md)。结合 [SMB 夹具](../tests/smb/fixture.py)核对服务端文件所有权：对仍可通信的读失败和取消，验证探针显式关闭；对断线和超时，先核实 libsmb2 的关闭与上下文销毁契约，再决定清理路径，保留原始读结果。
2. 补齐服务端的资源回收边界。若无法通过公开接口可靠清理连接持有的文件，将夹具放入独立子进程，父进程确认服务端退出后再检查和删除临时目录。不用固定等待时长，不吞清理异常，不跳过用例。
3. 用 `cmake --preset smb`、`cmake --build --preset smb`、`ctest --preset smb` 验证 Linux 和 Windows；依赖配置见 [CI 工作流](../.github/workflows/build.yml)。随后验证原有构建，补齐 SMB 技术评估、版本文档和仓库级 Claude Code 上下文。以修复提交对应的 CI 结果验收，不提前启动 V0.1。
