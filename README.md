# MiNAS Plus

面向小米智能存储的非官方增强客户端，目标是通过标准协议兼容通用 NAS，无需修改 NAS 固件。首期面向 Windows 11、Fedora KDE Wayland 和 Ubuntu 24.04+ 的 x86_64 桌面。

**V0.0.1 是工程预览版。** 可以启动中文窗口、查看版本、运行命令行帮助和服务进程冒烟测试。当前没有设备连接、账号登录、SMB、数据库、进程间通信或文件同步，不会访问 NAS。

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

只构建核心及其测试时，把上述预设名换成 `core`，无需安装 Qt。完整优化构建使用 `release`。

## 工程组成

| CMake 目标 | V0.0.1 职责 | 直接依赖 |
| --- | --- | --- |
| `minas_core` | 静态库，导出构建版本 | C++ 标准库 |
| `minas` | Qt Quick 窗口，C++ ViewModel 提供只读版本信息 | 核心、Qt Quick、Quick Controls 2 |
| `minas-cli` | 命令行帮助、版本与参数校验 | 核心、Qt Core |
| `minas-daemon` | 独立前台事件循环，支持启动自检 | 核心、Qt Core |
| `minas_core_tests` | 检查核心版本与 CMake 项目版本一致 | 核心 |

文件夹同步将作为首个可移除的业务模块。未来桌面任务交给独立 Daemon，移动端直接复用核心。其他模块可独立演进。了解[架构和数据安全](docs/architecture.md)、[里程碑](docs/roadmap.md)、[编码规范](docs/coding_style.md)与[仓库协作规则](AGENTS.md)。

## 许可

原创代码采用 [MIT 许可证](LICENSE)。第三方依赖按各自许可证使用和分发。本项目与小米官方无隶属关系。
