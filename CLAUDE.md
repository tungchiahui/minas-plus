# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## 接手项目

MiNAS Plus 是面向小米智能存储和通用 NAS 的非官方 MIT 客户端。通过标准协议扩展客户端能力，不改固件、不要求设备 Root。首期目标是 Windows 11、Fedora KDE Wayland 和 Ubuntu 24.04+ x86_64。与项目维护者用中文交流；注释和文档用中文，提交用英文 Conventional Commits。

先看 `git status --short --branch`，再读 [开发进度](docs/progress.md)，确认当前版本、开发基线和未验收项；以最新 `main` 作为开发基线，不从过期提交另起实现。V0.0.2 是只读 SMB 技术验证，不是产品 SMB 接入。范围及协作规则见 [AGENTS.md](AGENTS.md)，版本顺序见 [路线图](docs/roadmap.md)。按当前任务要求推进版本，不强推或绕过必要的质量检查。

## 构建和验证

从仓库根目录运行。需要 CMake 3.25+、Ninja、支持 C++23 的 GCC/Clang/MSVC；桌面依赖 Qt 6.4+。各平台包、Qt 套件和 Wayland 验证方式见 [开发指南](docs/development.md)。每个预设构建到 `out/<预设名>`；换编译器或 Qt 套件用新构建目录，自定义 Qt 前缀用 `CMAKE_PREFIX_PATH`。

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
ctest --preset debug -N                            # 列出已注册测试
ctest --preset debug -R '^gui[.]first_frame$'        # 只跑 GUI 首帧
```

同一套配置、编译、测试命令可换用 `release`（完整优化构建）、`headless`（CLI、Daemon，只有 Qt Core）或 `core`（仅核心及版本测试，无 Qt）。在桌面可运行 `out/debug/apps/gui/minas`；用 `out/headless/apps/cli/minas-cli --help` 和 `out/headless/apps/daemon/minas-daemon --smoke-test` 自检无界面入口。Windows 加 `.exe`。GUI 的 CTest 使用离屏软件渲染，不等同于原生 Wayland 或 Windows 11 实机验证。

`smb` 继承 `core`，打开 `MINAS_TEST_SMB`，要求 `BUILD_TESTING`、Python 3.10+（含 Impacket）和 libsmb2 开发库，无需 Qt。Debian/Windows 依赖安装和 vcpkg DLL 路径见 [CI 工作流](.github/workflows/build.yml)。

```sh
cmake --preset smb
cmake --build --preset smb
ctest --preset smb
ctest --preset smb -R '^smb[.]timeout$'             # 只跑 SMB 超时
```

Linux 格式和静态检查（先编译相应预设，生成编译数据库）：

```sh
git ls-files -z '*.cpp' '*.hpp' | xargs -0 clang-format --dry-run --Werror
git ls-files -z '*.cpp' ':!tests/smb/**' | xargs -0 clang-tidy -p out/debug --warnings-as-errors='*'
clang-tidy -p out/smb --warnings-as-errors='*' tests/smb/probe.cpp
cmake --build out/debug --target minas_qmllint
git diff --check
```

## 架构边界

- 三个入口各自链接 `minas_core`；核心从顶层 CMake 项目版本生成 `minas::version()`，目前不依赖 Qt。CLI 提供帮助和版本；Daemon 只有前台事件循环，尚未监听 IPC。核心不得依赖界面、Daemon 或 IPC 实现；关闭 `MINAS_BUILD_GUI` 不得查找 Qt 图形模块。
- GUI 通过 `qt_add_qml_module` 注册 `MiNAS` 模块。入口从 `qrc:/qt/qml/MiNAS/Main.qml` 加载窗口；`AppViewModel` 用 `QML_ELEMENT` 向 QML 暴露版本属性。QML 处理展示、布局和交互，C++ ViewModel 映射状态，GUI 主线程不做阻塞 I/O。
- `MINAS_TEST_SMB` 启用探针构建，由 CTest 调用。Python 夹具为每个场景提供临时只读回环共享、故障注入和结果核对，C++ 探针负责协商、列举、元数据和有界分块读取。产品目标不链接 libsmb2；参见 [SMB 验证边界](docs/smb_validation.md)，回归测试不访问真实 NAS。
- 长期设计：桌面 GUI/CLI 经本地 JSON-RPC 连接独立 Daemon，由后者持有任务和业务写入权；移动端直接复用核心，不绑定桌面 IPC。同步是编译期可移除的业务模块，不能成为公共服务的依赖。存储访问通过能力明确的提供者抽象，设备、账号、共享和访问端点分别建模。
- 文件安全约束见 [架构与数据安全](docs/architecture.md)：失败或不完整的扫描、权限不足、异常空共享均不是删除证据；写操作上线前必须有保护和失败测试。

实现范围以 [README.md](README.md) 为准；命名、所有权和 Qt/CMake 细则见 [编码规范](docs/coding_style.md)。提交前以改动涉及的预设和该提交的 CI 结果为准，不把计划或未实测平台写成已支持。
