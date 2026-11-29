# 平台与交付

## 平台方向

WDS 优先提供桌面创作与独立游戏导出。《风园》用于验证浏览器试玩。下表列出 W32 工程预览已验证的环境和后续发行条件。

## Web 范围

浏览器运行游戏、浏览器编辑器和远程访问桌面宿主是不同能力，应分别定义。原生动态插件、文件访问、线程、图形后端和网络限制可能影响浏览器实现，需要明确替代与降级策略。

离线架构说明页面是一份文档，不构成 Web 引擎或 Web 编辑器支持的证据。

## 当前支持矩阵

| 平台／能力 | 当前状态 | 需要的证据 |
| --- | --- | --- |
| Windows x64 桌面创作与运行 | 可搬移 Qt 工作台，编辑、试玩与独立导出已在 Windows 11 本机验证 | 第二台 Windows、独立创作者与实体输入验收待补 |
| Ubuntu 24.04 x64 桌面创作与运行 | 安装后运行 Qt 工作台与 CLI，从随包工程导出并通过 X11 图形冒烟 | 更多发行版、实体设备和公开分发待验 |
| macOS 15 arm64 桌面创作与运行 | 安装后运行 Qt 工作台与 CLI，独立游戏通过 Cocoa 上的 Apple Software Renderer 图形冒烟 | 签名、公证、分发及实体机创作流程待验 |
| Web 游戏运行 | Chrome 从静态 HTTP 加载《风园》的 WebAssembly 模块，完成 13 步回放与重开 | 其他项目、浏览器和输入设备待验 |
| Web 编辑与远程访问 | 范围评估中 | 存储、权限、协议与功能差异 |

### W11 原生构建与运行证据

GitHub Actions 使用 Qt 6.8.3。在 Ubuntu 24.04 x64 的 Xvfb/X11 与 macOS 15 arm64 的 Cocoa 环境分别构建工作台和 CLI，执行行为往返，并打开同一场景生成 PNG。Linux 验收环境缺少中文字体，截图中的中文标签显示为方框。 [原生构建日志与截图](https://github.com/bailacking/worlddesign-studio/actions/runs/44248255465)

### W24 远征验证

Ubuntu 24.04 与 macOS 15 的 C++ CLI 构建和无界面回归通过，包含两条远征生成、回放和中断存档复验。图形启动和独立发行包在 Windows x64 验证。 [双平台回放](https://github.com/bailacking/worlddesign-studio/actions/runs/45088063465) · [工程验收](../project/w18-w24-expeditions.md)

### W32 桌面与浏览器验证

从三个桌面归档分别安装，打开随包《风园》，导出当前修订，检查发布锁、存档槽和图形启动。WebAssembly 试用包及 SDK 验收与浏览器回放一起记录。[W32 平台证据](../project/w25-w32-systems.md#w32-浏览器与插件-sdk) · [试用入口](../../README.md#快速体验)

## 发布要求

每个发行版本声明可支持任务、插件组合、依赖和最低环境。验证安装、升级、卸载、项目迁移及恢复；说明未覆盖的设备与已知问题。构建成功不等于运行支持，其他操作系统的结果不能代替本机平台证据。

发布包只含需要的内容和许可声明。公共地址、签名、更新渠道及发布权限在实际发行流程建立时确定。

### Windows x64 发布包

W7 的首个发行目标为 Windows 10 或更新的 x64 桌面环境，显卡驱动需支持 OpenGL 3.3。本机验收在 Windows 11 x64 上完成。播放器静态链接 WDS 二维与三维方块运行能力、raylib、GLFW 与 C++ 运行库，使用 Windows 自带的系统 DLL。构建时从可执行文件导入表核对直接依赖，GLFW 在启动时加载系统 OpenGL。

- `Play.exe` 从所在文件夹读取发布锁，校验内容后启动。运行只用包内游戏数据和系统图形组件。
- `game/wds.project.json` 记录指定的保存修订。资源从入口场景沿清单的 `refs` 递归收集，循环引用只复制一次。包内资源路径相对 `game`。
- `wds.release.json` 记录目标、项目 ID、修订、入口、内置插件版本、静态依赖、系统 DLL、构建工具链及文件大小和 SHA-256。SHA-256 用于检查内容一致性。每个被锁定的文件在启动时核对。
- 带 W11 行为的场景需要声明 `behavior_format: 1` 的 Windows 运行包。带 W13 地块的场景需要 `terrain_format: 1`。带 W14 物品系统的场景需要 `workshop_format: 1`。三维方块场景需要 `voxel_format: 1`。旧运行包仍可导出使用其声明能力的工程。
- `licenses` 保留运行时许可和适用的项目素材许可。源项目根目录的可选 `LICENSE` 收录为 `licenses/project.txt`。可为单项资源添加 `<资源文件>.license.txt`，例如 `assets/courier.png.license.txt`。发布时随该资源收录到 `licenses/assets/<资源 ID>/notice.txt`。

导出只读源项目，用临时同级目录准备和校验，成功后一次性公布为新文件夹。单个文件上限 64 MiB，锁清单上限 16 MiB，锁定文件合计上限 256 MiB。导出动作保留已有文件夹。 [构建与运行](../engineering/development.md#导出-windows-x64-游戏)

### 桌面发布包

W32 将 Windows 的修订绑定、资源闭包和 SHA-256 发布锁扩展到 Ubuntu 24.04 x64（X11）和 macOS 15 arm64（Cocoa）。用 `-DWDS_BUILD_POSIX_PLAYER=ON` 构建 `wds_player` 和 `wds_cli`，安装 `Tools` 与 `NativeRuntime` 组件。启用 Qt 工作台时，`Workbench` 组件也携带本机运行套件。Linux 构建依赖 X11 开发库和 OpenSSL 3 Crypto，macOS 构建使用系统框架。发布锁记录实际链接的系统库。

工作台通过「项目」菜单导出当前保存修订。CLI 语法为 `wds_cli project export PROJECT REVISION TARGET NEW_DIRECTORY`，其中 `TARGET` 是 `linux-x64` 或 `macos-arm64`。从终端运行导出目录中的 `./Play`。`./Play --check` 校验发布锁、场景和规则。Linux 播放器使用 OpenGL 3.3，macOS 播放器使用 OpenGL 2.1。macOS 原型以可执行目录交付，签名和公证在发行阶段处理。Windows 仍使用 [Play.exe](#windows-x64-发布包)。
