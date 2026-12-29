# 开发与验证

从仓库根目录执行命令。使用 CMake 3.25+、Ninja 和支持 C++23 模式的编译器。建议 GCC 13+、Clang 18+ 或 Visual Studio 2022 的新版 MSVC v143。Qt 最低 6.4，使用与编译器和架构匹配的套件。当前目标和依赖见 [README](../README.md#工程组成)。

本指南中的 Linux 命令用于原生源码构建。Linux 桌面主发行格式已决定为 Flatpak，但 manifest、沙箱权限和 Flathub 提交尚未实现；相关验收见[路线图](roadmap.md)。

## Windows 11 x64

在 PowerShell 中安装工具。已有 Visual Studio 时可通过 Visual Studio Installer 添加“使用 C++ 的桌面开发”、MSVC x64 工具和 Windows SDK。

```powershell
winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
winget install --id Kitware.CMake -e
winget install --id Ninja-build.Ninja -e
winget install --id Python.Python.3.12 -e
```

重新打开 **Developer PowerShell for VS 2022**，选择 x64 环境。可用 Qt 官方安装器安装 MSVC 2022 64-bit 的 Qt Base 和 Qt Declarative（含 Quick、Controls、Shapes），也可用 aqtinstall 安装以下版本。已有 Qt 时只需将 `$qt` 指向对应套件。

```powershell
py -3.12 -m pip install --user aqtinstall
$kits = Join-Path $env:LOCALAPPDATA "Qt"
py -3.12 -m aqt install-qt windows desktop 6.8.2 win64_msvc2022_64 -O $kits
$qt = Join-Path $kits "6.8.2\msvc2022_64"
$env:CMAKE_PREFIX_PATH = $qt
$env:PATH = "$qt\bin;$env:PATH"
$env:CXX = "cl"
cmake --preset release
cmake --build --preset release
ctest --preset release
.\out\release\apps\cli\minas-cli.exe --version
.\out\release\apps\daemon\minas-daemon.exe --smoke-test
.\out\release\apps\gui\minas.exe
```

遇到编译器探测失败时先检查 `Get-Command cl, cmake, ninja`。使用 Ninja 单配置生成器时切换到 debug 预设即可构建调试版。运行时 Qt DLL、平台插件和 QML 模块必须来自同一套件。

## Fedora KDE Wayland x86_64

```sh
sudo dnf install gcc-c++ clang cmake ninja-build qt6-qtbase-devel \
  qt6-qtdeclarative-devel qt6-qtdeclarative qt6-qtwayland libsecret \
  libglvnd-devel libxkbcommon-devel clang-tools-extra
```

在 KDE Wayland 会话中运行下方 Linux 命令。可使用 `QT_QPA_PLATFORM=wayland ./out/debug/apps/gui/minas` 明确验证原生 Wayland 后端。

## Ubuntu 24.04+ x86_64

```sh
sudo apt-get update
sudo apt-get install build-essential clang cmake ninja-build qt6-base-dev libqt6sql6-sqlite \
  libsecret-tools \
  qt6-declarative-dev libqt6opengl6-dev qt6-qpa-plugins qt6-wayland \
  qml6-module-qtqml qml6-module-qtqml-models qml6-module-qtqml-workerscript \
  qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts \
  qml6-module-qtquick-shapes \
  qml6-module-qtquick-templates qml6-module-qtquick-window clang-format clang-tidy
```

## Linux 构建、运行和测试

```sh
CXX=g++ cmake --preset debug
cmake --build --preset debug
ctest --preset debug
./out/debug/apps/cli/minas-cli --help
./out/debug/apps/cli/minas-cli --version
./out/debug/apps/daemon/minas-daemon --smoke-test
./out/debug/apps/gui/minas
```

`minas-daemon` 无参数时在前台运行事件循环，可用 Ctrl+C 结束。它不安装系统服务。CLI 无参数显示帮助。GUI 需要图形会话，自动化测试使用离屏软件渲染，以下命令可单独复现。

```sh
CXX=clang++ cmake --preset release
cmake --build --preset release
ctest --preset release
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QT_SCALE_FACTOR=2 \
  ./out/release/apps/gui/minas --smoke-test
```

## 预设与开关

预设生成到 `out/<预设名>`，禁止在源文件目录就地生成。更换编译器或 Qt 版本时使用新的构建目录。自定义 Qt 可通过环境变量 CMAKE_PREFIX_PATH 指定安装前缀，个人设置可放在未跟踪的 CMakeUserPresets.json。

| 预设 | 配置 | 默认产物 |
| --- | --- | --- |
| debug | Debug | 核心、三个入口和测试 |
| release | Release | 核心、三个入口和测试 |
| headless | Release | 核心、存储、IPC、CLI、Daemon 和测试，只需 Qt Core、Qt Network、Qt SQL |
| core | Debug | 核心及版本测试，无需 Qt |
| smb | Debug | 继承 `core`，额外编译只读 SMB 测试探针，无需 Qt |

`MINAS_BUILD_GUI`、`MINAS_BUILD_CLI`、`MINAS_BUILD_DAEMON`、`MINAS_BUILD_STORAGE`、`MINAS_BUILD_IPC` 和 `BUILD_TESTING` 可分别设为 ON 或 OFF，默认均开启。GUI 需要 Storage 和 IPC；关闭 IPC 后 CLI/Daemon 仍可单独构建，但不提供 IPC 功能。`MINAS_TEST_SMB` 默认关闭，启用时要求 `BUILD_TESTING=ON`。关闭 GUI 后工程不查找 Quick、QML 或 Gui。可用下列命令核验。

```sh
cmake --preset core
cmake --build --preset core
ctest --preset core
cmake --preset headless
cmake --build --preset headless
ctest --preset headless
ldd out/headless/apps/cli/minas-cli
ldd out/headless/apps/daemon/minas-daemon

# 仅生成核心与 Daemon，不构建测试
cmake --preset headless -B out/daemon -DMINAS_BUILD_CLI=OFF -DBUILD_TESTING=OFF
cmake --build out/daemon
```

## SMB 回环测试

CI 的 Linux SMB 作业使用 Debian trixie，依赖 `libsmb2-dev` 与 `python3-impacket`。Windows 使用 `libsmb2:x64-windows`、Python 3.12 和 `impacket==0.13.0`；使用 vcpkg 安装前缀配置 `CMAKE_PREFIX_PATH`，并将其 `bin` 加入 `PATH` 供探针加载 DLL。完整设置见 [GitHub Actions](../.github/workflows/build.yml)；可通过 `-DPython3_EXECUTABLE=<解释器路径>` 选用已安装 Impacket 的 Python。

```sh
cmake --preset smb
cmake --build --preset smb
ctest --preset smb
ctest --preset smb -R '^smb[.]timeout$'
```

仅绑定回环随机端口，不传入真实端点或凭据。协议和错误语义见 [SMB 技术验证](smb_validation.md)。

## 质量检查与边界

```sh
git ls-files -z '*.cpp' '*.hpp' | xargs -0 clang-format --dry-run --Werror
git ls-files -z '*.cpp' ':!tests/smb/**' | xargs -0 clang-tidy -p out/debug --warnings-as-errors='*'
clang-tidy -p out/smb --warnings-as-errors='*' tests/smb/probe.cpp
cmake --build out/debug --target minas_qmllint
git diff --check
```

CTest 验证构建版本、CLI/Daemon 帮助与错误参数、Daemon 事件循环和 GUI 首帧。若 QML 加载失败或首帧超时，冒烟测试返回失败。排查模块缺失时检查 Qt 套件版本、Controls 的 Basic 样式、Templates、Shapes、Window 和 WorkerScript 包。部分发行版只提供运行时插件，CMake 可能提示缺少插件链接目标，必须继续核验实际启动。

V0.3 本地 IPC 测试使用随机 socket 名称和合成请求，覆盖 JSON-RPC 帧上限、协议协商、未协商调用拒绝和断线重连。先在一个终端运行 Daemon，再从另一个终端查询服务状态：

```sh
./out/debug/apps/daemon/minas-daemon
./out/debug/apps/cli/minas-cli --daemon-status
```

Daemon 尚未启动时状态查询返回失败，不会尝试连接 NAS。

离屏测试不能验证原生窗口系统、硬件渲染或真实多屏切换。桌面验收需检查中文、最小窗口、缩放、键盘焦点、版本弹窗与关闭操作。未来文件测试限定在临时目录和模拟后端，禁止读写真实 NAS 数据。

[GitHub Actions](../.github/workflows/build.yml) 配置 Ubuntu 24.04 的 GCC/Clang、无界面与纯核心构建，Windows Server 2022 的 MSVC x64 完整和无界面构建。以具体提交的工作流结果为准，Windows 11 与 Fedora KDE Wayland 仍需单独实机验证。
