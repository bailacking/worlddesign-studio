# WDS · World Design Studio

**让每一个人，都能创造自己的世界。**

WDS 是面向人类与 AI 共同创作的开放式游戏引擎与开发平台。项目以可组合的插件体系为基础，将图形界面、命令行、代码与可视化编辑连接到统一的项目模型和操作能力。

**W32 工程预览**覆盖 Windows x64、Ubuntu 24.04 x64 和 macOS 15 arm64。三桌面可编辑、试玩和独立导出二维与三维方块项目。原创《风园》另有经过 Chrome 验证的 WebAssembly 试玩。

## 快速体验

| 想体验什么 | 从哪里开始 |
| --- | --- |
| 桌面工作台 | 从通过的 **Quality** 构建下载对应平台的工作台归档，完整解压后启动。打开随附的 `examples/w25-lab`，按 **F5** 试玩《风园》，再从 **项目** 菜单导出本机成品。[构建产物](https://github.com/bailacking/worlddesign-studio/actions/workflows/quality.yml?query=branch%3Amain) · [源码构建](docs/engineering/development.md#运行现代工作台) |
| 浏览器试玩 | 从通过的 **Expedition replay** 运行下载 `wds-web-garden`，解压后通过本地 HTTP 打开，体验采集、种植、跨区往返和烹饪。[构建产物](https://github.com/bailacking/worlddesign-studio/actions/workflows/expedition.yml?query=branch%3Amain) · [运行与构建说明](examples/web-garden/README.md) |
| 双类型原创样例 | 《大帅的方块世界》包含轨道、光照和水火交互。《铜脊接力》和《芦风博物队》可生成可续编的远征工程并导出。[方块世界](examples/voxel-workyard/README.md) · [原创远征](examples/w24-expeditions/README.md) |

Actions 归档是阶段试用包，下载随构建产物保留期开放。工作台默认使用简体中文，可从 **设置 → 界面语言** 即时切换英文。

## 当前能力

- **项目与编辑**支持导入场景、数据、PNG 和 UTF-8 文本，在二维视口编辑实体，在方块视口编辑地形。工程是可携带的普通文件夹。[工作台](docs/architecture/workbench.md)
- **行为与 AI 协作**通过共享操作按修订预览和提交改动。代码与节点图可编辑同一行为参数，离线适配器验证了授权、预算、暂停与人工接管。[同一参数的受控修改](examples/shared-behavior/README.md#同一参数的受控修改) · [受控 AI 样例](examples/w16-delivery/README.md#单独试用配色和-ai)
- **Git 协作与插件**支持按稳定 ID 比对资源、逐字段解决冲突和恢复。工作台可安装、替换和卸载原生配色模块，并诊断版本兼容问题。[协作验证](docs/project/w25-w32-systems.md#w31-双工作树验证) · [插件 SDK](examples/plugin-sdk/README.md)
- **桌面发布**在 Windows、Ubuntu 和 macOS 打包指定修订与依赖资源，独立播放器启动时校验 SHA-256 发布锁。[平台与交付](docs/architecture/platforms.md)

## 产品方向

- **一切皆插件**：精简运行基础负责组合与生命周期，具体创作能力通过公开契约提供。默认发行组合覆盖完整基础工作流，用户可安装、卸载、替换和分享组合。
- **人与 AI 平等创造**：不同入口共享项目状态与操作能力，AI 自主程度由创作者控制，人类可随时理解、修改和接管工作。
- **统一的创作语义**：代码与可视化逻辑共享底层语义，同一资源可提供多种编辑形式；转换边界和冲突处理规则清晰可见。
- **开放的项目资料**：普通文件夹保存源内容，资源编号与路径共同维持引用，自动项目说明帮助人类与 AI 理解项目。
- **2D 与 3D 并行发展**：共享通用逻辑，渲染、物理与空间处理分别优化。桌面优先，将 Windows、Linux、macOS 与 Web 的约束纳入架构研究。

按 [50 周开发计划](docs/project/50-week-plan.md)推进平台建设。目标是各用 **30 分钟**从零资产复刻《我的世界》Java 1.16.5 与《饥荒》单机原版、巨人国和海难在 2017 年前的内容，并各用 **60 分钟**从新需求制作同量级方块与非方块游戏。四项均需交付可玩成品和可续编工程。 [方块验收](docs/project/voxel-benchmark.md) · [饥荒验收](docs/project/dontstarve-benchmark.md)

## 文档入口

| 读者任务 | 入口 |
| --- | --- |
| 理解产品目标与范围 | [愿景与设计原则](docs/product/vision.md) · [产品范围](docs/product/scope.md) |
| 理解各系统如何协作 | [系统架构](docs/architecture/overview.md) · [离线架构图解](docs/architecture.html) |
| 开展工程设计与原型开发 | [开发指南](docs/engineering/development.md) · [长期维护](docs/engineering/quality.md#长期维护) · [技术评估](docs/engineering/technical-evaluation.md) |
| 认领任务与查看里程碑 | [最终版 50 周计划](docs/project/50-week-plan.md) · [并行开发计划](docs/project/parallel-delivery.md) · [实施路线](docs/project/roadmap.md) |
| 研究相关技术 | [DeepSeek Harness 专题](docs/research/deepseek-harness.md) · [相关项目](docs/research/landscape.md) |
| 参与项目 | [贡献指南](CONTRIBUTING.md) · [社区治理](docs/community/governance.md) · [社区规范](CODE_OF_CONDUCT.md) |

完整章节见 [文档中心](docs/README.md)。直接使用浏览器打开 `docs/architecture.html` 可离线阅读架构图与主题说明，无需服务器或外部资源。

## 开发状态

主线包含 W1–W32 的阶段实现。W32 用同一个《风园》工程验证了三桌面安装、导出、包校验与图形启动。W30 两款原创远征各轮共覆盖 475 个站点、37 条配方和 144 条补给链，三个种子共检查 12 份 Windows 独立包。[逐周交付](docs/project/roadmap.md#周交付记录) · [W25–W32 验收证据](docs/project/w25-w32-systems.md)

待签收项包括 W8 的独立创作者和第二台 Windows、W12–W16 的发起人操作与真实模型用量、W29 的双实体设备联机和键盘输入，以及两款指定参考游戏的完整对照。历史《饥荒》候选构建 `198251` 仍待运行取证。[W8 验收](docs/project/w8-acceptance.md) · [W16 验收](docs/project/w16-shared-delivery.md) · [参考验收](docs/project/w17-w24-reference-audit.md)

## 开源与协作

WDS 由王大帅发起，以 **MIT** 许可证开放自有且有权授权的代码与文档。欢迎参与、复用、商业应用和独立衍生。贡献者地位平等，维护权限对应具体责任；插件评价依据用户体验与公开证据。

[标准许可文本](LICENSE) · [中文许可说明](docs/legal/license.md)

**自强不息，止于至善。功成不必在我，成功一定有我。**
