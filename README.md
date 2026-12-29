# MiNAS Plus

面向小米智能存储的非官方增强客户端，目标是通过标准协议兼容通用 NAS，无需修改 NAS 固件。首期面向 Windows 11、Fedora KDE Wayland 和 Ubuntu 24.04+ 的 x86_64 桌面。

Linux 桌面版以 **Flatpak 作为主发行格式**。应用将使用经过验证的 Qt 6 runtime/SDK，不依赖宿主发行版提供的 Qt 版本；Flatpak 打包和 Flathub 提交仍属后续工作。Ubuntu 22.04 等更广泛的宿主兼容性需经实际 Flatpak 验收后再承诺。

**V0.0.2 是开发预览版。** 可以启动中文窗口、查看版本、运行命令行帮助和服务进程冒烟测试。SMB 仅用于可选的只读回环测试，不接入产品。V0.2 设备页可保存本地设备元数据，并将凭据交给系统安全存储；V0.3 已建立 GUI/CLI 与独立 Daemon 的首个本地 JSON-RPC 状态通道，设备目录迁移仍在进行。当前不会访问 NAS、发起 NAS 网络连接或执行文件同步。开发与验收状态见[当前进度](docs/progress.md)。

## 快速验证

安装 CMake 3.25+、Ninja、支持 C++23 的编译器和 Qt 6.4+。见[开发指南](docs/development.md)中的 Windows、Fedora 和 Ubuntu 依赖清单。

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

在桌面启动 `out/debug/apps/gui/minas`，点击“查看版本信息”可查看应用及 Qt 运行库版本。Windows 可执行文件带 `.exe` 后缀。无桌面时可使用以下入口。

```sh
cmake --preset headless
cmake --build --preset headless
ctest --preset headless
out/headless/apps/cli/minas-cli --help
out/headless/apps/daemon/minas-daemon --smoke-test
```

只构建核心及其测试时，把上述预设名换成 `core`，无需安装 Qt。完整优化构建使用 `release`。可选 `smb` 预设独立于三个入口，详见 [SMB 测试命令](docs/development.md#smb-回环测试)及[验证范围](docs/smb_validation.md)。

## 工程组成

| CMake 目标 | 当前职责 | 直接依赖 |
| --- | --- | --- |
| `minas_core` | 静态库，导出构建版本 | C++ 标准库 |
| `minas_ipc` | 当前用户本地 socket、JSON-RPC 2.0 帧和版本协商 | Qt Core、Qt Network |
| `minas_storage` | 设备元数据、偏好和系统凭据服务 | 核心、Qt Core、Qt SQL |
| `minas` | Qt Quick 窗口，通过本地 IPC 显示 Daemon 状态 | 核心、IPC、存储、Qt Quick、Quick Controls 2 |
| `minas-cli` | 帮助、版本和 `--daemon-status` 状态查询 | 核心、IPC、Qt Core |
| `minas-daemon` | 独立前台服务和本地 JSON-RPC 端点 | 核心、IPC、Qt Core |
| `minas_core_tests` / `minas_storage_tests` / `minas_ipc_tests` | 核心、存储及隔离本地 socket 测试 | 对应库 |
| `minas_smb_probe`（可选） | 回环共享的只读集成测试 | libsmb2；测试夹具用 Python 和 Impacket |

文件夹同步将作为首个可移除的业务模块。未来桌面任务交给独立 Daemon，移动端直接复用核心。其他模块可独立演进。了解[架构和数据安全](docs/architecture.md)、[里程碑](docs/roadmap.md)、[编码规范](docs/coding_style.md)与[仓库协作规则](AGENTS.md)。

## 许可

原创代码采用 [MIT 许可证](LICENSE)。第三方依赖按各自许可证使用和分发。本项目与小米官方无隶属关系。
