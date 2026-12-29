# MiNAS Plus 仓库协作规则

本文件适用于整座 Monorepo。修改前阅读 README、相关 docs、就近的 AGENTS.md，检查当前分支、提交、Git 状态和工具链。保留用户改动、MIT LICENSE 和历史。按任务要求可在 `main` 或独立分支上工作，不强推。提交使用英文 Conventional Commits。

## 范围与依赖

- 非官方小米智能存储增强客户端，通过标准协议兼容通用 NAS，不改固件。首期 Windows 11、Fedora KDE Wayland、Ubuntu 24.04+ x86_64；Linux 桌面以 Flatpak 为主发行格式，Qt 6 runtime/SDK 经验证后固定使用。Ubuntu 22.04 等宿主兼容性须验收后再承诺。未来支持 Android、iOS、macOS、Linux ARM64 和无桌面服务器。
- 当前推进 V0.3 本地 IPC：三个产品入口仍为工程预览，SMB 只进入可选回环测试。以 [README](README.md) 区分实现和计划，以 [开发进度](docs/progress.md) 核对工作分支和验收。按 [路线图](docs/roadmap.md) 逐步落地，不提前堆叠空目录、占位类或未使用的依赖。
- C++23、Qt 6、Qt Quick/QML、MVVM、按目标配置的 CMake 与 Ninja。支持源码外 Debug/Release、GCC/Clang/MSVC。保留 GUI、CLI、Daemon、测试独立开关。核心可使用 Qt Core 等非图形能力，禁止依赖 GUI、Daemon、IPC。关闭 GUI 时不得查找或链接图形组件。
- 桌面 GUI、CLI 未来经 QLocalSocket/QLocalServer 和 JSON-RPC 2.0 访问独立 Daemon。关闭 GUI 不影响任务。移动端直接复用核心并接入系统后台调度。平台差异限于适配层。中文界面可翻译、可缩放，适配高 DPI，QML 仅展示与交互，主线程禁止阻塞 I/O。
- 配置、数据库、设备、凭据、调度、日志、网络、传输、事件和生命周期属于公共服务，禁止反向依赖业务模块。业务模块编译期注册，暂不引入动态插件。移除同步后核心、公共服务和其他业务仍可构建运行。
- 通过 IStorageProvider 区分设备、账号、共享和端点。先做 Local/SMB，再考虑 WebDAV、SFTP、S3。设计流式读写、元数据、取消、超时、变更通知和能力查询，能力未知时保守处理。
- 优先标准库与 Qt。按需评估 libsmb2、BLAKE3、spdlog、Qt Network/Concurrent/SQL、vcpkg 及各自许可证。偏好用 QSettings，业务数据用带迁移的 SQLite，凭据用系统安全存储。源码、提交、样例、日志、测试输出禁止包含真实设备地址、凭据和私人路径。

## 同步安全边界

- 自研可移除同步模块，维护完整本地副本。规划多任务、单向与双向、过滤、手动/定时/实时触发、限速和冲突保留。分离 Scanner、Planner、Executor、Repository、ConflictResolver。Dry Run 不写文件或成功基线。
- 比较本地、远端和上次成功基线。时间戳仅作线索。首次预览并确认，冲突保留双方，批量删除先拦截再确认。断网、异常空共享、扫描不完整、基线丢失时一律禁止传播删除。
- 相应保护及失败测试先于写操作上线。写前复核并发变化，使用临时文件校验和安全替换，成功后才更新基线。覆盖崩溃恢复、空间不足、重命名、Unicode、大小写、保留名、符号链接与目录嵌套。测试仅用临时目录和模拟后端，禁止操作真实 NAS 数据。细则见[架构文档](docs/architecture.md)。

## 提交前

- 遵循[编码规范](docs/coding_style.md)。英文标识符，中文注释和文档。RAII、明确所有权、尾置返回类型，按需用 std::expected。避免可变全局状态和过度抽象。用 .hpp/.cpp、#pragma once。文件目录、函数变量用 snake_case，成员尾加下划线，类型及 QML 文件用 PascalCase，常量用 kPascalCase，Qt 接口按惯例。
- 同步维护实现、测试和文档。按[开发指南](docs/development.md)执行适用预设的配置、编译、CTest、格式及静态检查。涉及边界时验证 core 和 headless，涉及 GUI 时验证首帧和缩放。不得跳过失败用例或降低检查标准来换取通过。
- 检查 git diff 与暂存区，勿夹带构建产物、无关重构或本机路径。汇报实测环境、命令、结果、未验证项及阻碍。未经运行的 CI 不得标为通过。
