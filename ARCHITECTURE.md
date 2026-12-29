# CS2 Map Importer — 架构参考 (Single Source of Truth)

本文档是 `cs2-map-importer` 的架构单一事实源（Disclosed Reference），定义五层垂直架构、CMake 物理隔离、**Deep Module（深模块）**原则、**Single-Point Defense（单点契约防御）**规则与跨层数据流。具体类、精确头文件与调用范式见 [`agents/INDEX.md`](agents/INDEX.md)。

---

## 1. 五层垂直架构与 CMake 物理隔离

```mermaid
flowchart TD
    UI["Presentation / UI<br/>(cs2importer_ui)<br/>QML Tabs & Shared Components, ViewModels, MainController"]
    APP["Application<br/>(cs2importer_application)<br/>Import/Scan Services, AsyncTaskRunner & AsyncTaskSlot, DTOs, Leases, TaskLogService"]
    WF["Workflow<br/>(cs2importer_workflow)<br/>Common Building Blocks + Material/Model/Particle/Soundscape Pipelines"]
    DOM["Domain<br/>(cs2importer_domain)<br/>Asset, Audio, Bsp, Game, Map, Material, Model, Package, Particle, Tool"]
    CORE["Core<br/>(cs2importer_core)<br/>Async, Binary, Error, FileSystem, Hash, KeyValues/KV3, Logging, Path, Process, Result, Temp"]

    UI -->|PUBLIC/link| APP
    APP -->|PRIVATE| WF
    APP -->|PRIVATE| DOM
    WF -->|PUBLIC| DOM
    DOM -->|PUBLIC| CORE
```

### 1.1 CMake 编译期物理隔离

目录名本身不构成架构边界，真正的边界由 CMake 目标链接与可见性强制执行：

| CMake 目标 | 项目层链接 | 可见性约束与隔离效果 |
| :--- | :--- | :--- |
| `cs2importer_core` | 无（仅 `PRIVATE Qt6::Core`） | 通用基础设施，零 Valve / UI / Application 依赖，可独立复用。 |
| `cs2importer_domain` | `PUBLIC cs2importer_core` + `Qt6::Core` + `Qt6::Gui`<br/>`PRIVATE Qt6::ZlibPrivate` | 独占 Valve/Source 1 & 2 领域规则与全原生 C++20 解析/转换/编码引擎；Deflate 解压使用 `Qt6::ZlibPrivate` 私有链接，公共头文件不暴露内部压缩或解析实现。 |
| `cs2importer_workflow` | `PUBLIC cs2importer_domain` + `cs2importer_core` + `Qt6::Core` | 编排多步骤导入/转换流水线及跨流水线共享资产读/回滚/编译原语，不感知 Application 或 UI。 |
| `cs2importer_application` | `PRIVATE cs2importer_workflow`<br/>`PRIVATE cs2importer_domain`<br/>`PUBLIC cs2importer_core` + `Qt6::Core` + `Qt6::Gui` | **`Workflow` 与 `Domain` 均为 `PRIVATE` 链接**，编译期物理阻断 `UI` 传递包含或调用 `Domain`/`Workflow` 头文件。Application 面向 UI 的头文件通过前置声明（如 `VpkIndex`、`ImportContext`）隔离底层类型。 |
| `cs2importer_ui` | `PUBLIC cs2importer_application` + Qt/QML | 仅消费 Application 门面与 DTO，不直接链接 `Domain`/`Workflow`/`Core`（也不 include `Core/Logging/*` 或 `Core/FileSystem/*`）。 |
| `cs2importer` (主程序) | 组合根 (`src/Main.cpp`) + QML + `qt_add_translations` | 唯一装配所有服务与共享实例（共享 `VpkSignatureLeaseService`、`VpkIndexService`、`ImportPrerequisiteService`、`TaskLogService` 及各导入服务）的组合根。 |

> Qt 模块（如 `Qt6::Core`、`Qt6::Gui`）与 `third_party/` 库不属于项目分层，由实际消费的最底层按需链接。`src/Legacy/` 未接入默认构建，仅作迁移参照。

### 1.2 各层职责归属

* **Presentation / UI (`src/UI/`, `src/qml/`)**：`MainController`（统一 `isBusy` 状态、路径转原生、扫描/导入派发与关闭取消）、`GameViewModel`、`LogViewModel` / `LogMessageListModel`；四标签页（`MapTab`、`ModelTab`、`ParticleTab`、`MaterialTab`）及共享组件（`SourceFileListBox`、`OptionsGroupBox`、`ImportActionBar`、`GameSelectorBox`、`StyledCheckBox`、`LogWindow`、`ToolLogWindow`）。仅做输入收集、Application DTO 转发与信号渲染。
* **Application (`src/Application/`)**：面向 UI 的门面与 DTO 转换；通过 `AsyncTaskRunner` 调度异步任务，通过 `AsyncTaskSlot` 复用单飞并发状态槽（PassKey + `create()` 工厂 + `weak_from_this().lock()` + `qScopeGuard` 回滚 + `QueuedConnection` 信号发射）；通过 `Common::Internal::ImportServiceHelpers` 复用多地图批量扫描与搜索目标解析；管理宿主探测（`SteamLibraryDetector` / `GameDetectService` / `GameEnvironmentService`）、排他文件租约（`VpkSignatureLeaseService`）、按游戏分类的单包 SHA-256 粒度 VPK 索引缓存（`VpkIndexService`）、通用导入前置（`ImportPrerequisiteService`）、日志投递门面（`TaskLogService`）以及业务服务（`MaterialConvertService`、`ModelImportService`、`ParticleImportService`、`SoundscapeConvertService`）。
* **Workflow (`src/Workflow/`)**：
  * `Workflow::Common` 共享流水线基座：`ImportContext`（取消/日志/延后进度）、`MultiSourceAssetReader`（多源内存读取）、`ArtifactRollbackTracker`（跨 content/game 双目录逆序回滚）、`ResourceCompileHelper`（批量编译）、`VtexAssetExporter`（VTF→PNG/MKS/VTEX）、`AssetLocator`、`AssetExtractor`、`BspDecompileWorkflow`、`BspEmbeddedExtractor`、`VtfExtractor`。
  * 业务流水线：`MaterialConvertWorkflow`（普通 VMT / 显式 Sprite / 天空盒 / legacy VMAT 升级三轨转换）、`ModelImportWorkflow`（原生 `.mdl/.vvd/.vtx/.phy/.ani` → FBX 7.4 + modeldoc41 + 关联 PBR 材质 + 官方角色骨架重定向）、`ParticleImportWorkflow`（原生 C++20 PCF → vpcf66 bv=12 + 跨 PCF 闭包 + 材质/模型依赖协同）、`SoundscapeConvertWorkflow`。
* **Domain (`src/Domain/`)**：确定性 Valve/Source 业务规则与全进程内原生 C++20 引擎——`Asset`（路径规范化与零开包定位策略）、`Audio`（Soundscape → KV3 `.vsndevts`）、`Bsp`（原生 BSP → VMF 反编译器）、`Game`（Steam VDF/ACF 解析、`GameRegistry`、`GameInfoParser`、`SearchPathResolver`、`GameInstallationResolver`、`GameValidator`）、`Map`（`MapAssetScanner`：VMF/BSP 材质、天空盒、模型、BSP 粒子清单扫描）、`Material`（VMT 解析 + 递归 Patch 展平 + legacy VMAT、`MaterialTranslator`、`MaterialProxyCompiler`、`MaterialTextureSynthesizer`、`VtexBuilder`、`VtfCodec`、`TgaCodec`、`TextureIO`、`ColorSpace`、`SkyboxCubeBuilder`、`TextureProcess` PBR 管线）、`Model`（`Source1ModelParser`、`Cs2CharacterSkeletonLoader`、`CharacterRigRetargeter`、`ModelFbxWriter`、`ModelVmdlWriter`、`Internal::ModelMath`）、`Package`（`PackArchive`、`PackArchivePool`、`VpkIndex`/`VpkArchiveIndex`/`VpkIndexBuilder`、`BspPackExtractor`、`Internal::BspHeader`/`ZlibHelper`/`Lzma1Decoder`）、`Particle`（`DmxBinaryReader`、`PcfParser`、`ParticleOperatorCatalog`、`ParticleTranslator`、`VpcfKv3Writer`）、`Tool`（`Cs2PathLayout`、`ResourceCompilerTool`、`ResourceInfoTool`、`*LogParser`、`ToolErrors`；`Source1ImportTool` 保留但不用于新流水线）。
* **Core (`src/Core/`)**：通用基础设施——`Async`（`CancellationToken`）、`Binary`（`BinaryReader` / `BinarySpanReader`）、`Error`（`ExecutionGuard`、`Error`、`Exception`、`ErrorCode`）、`FileSystem`（`FileSystem`、`AtomicFile`、`DirectorySnapshot`、`FileLease`）、`Hash`（`Sha256`）、`KeyValues`（KV1/VDF/VMF/VMT 流式读写 + `Kv3Document`/`Kv3Writer`）、`Logging`（`LogManager`、`TaskLoggingContext`、`TaskFileSink`、`ApplicationLogger`）、`Path`（`FilesystemPath` Tier 1/2 + `PathUtils`）、`Process`（`ProcessRunner`）、`Result<T>`（含 `propagateNonSuccess` / `map`）、`Temp`（`TempFile`、`TempDirectory`）。

---

## 2. Deep Module（深模块）与删除测试（Deletion Test）

设计或评审任意类、服务或接口时，优先构建**深模块（Deep Module）**：**窄而稳定的公开接口，隐藏厚重、高内聚的实现**。

### 删除测试（Deletion Test）

在保留或新增包装类、中间模型或虚接口前，执行删除测试：

> **“如果删除该类并让调用方直接对接下层模块，是否会丢失真正的不变式、策略抽象或架构边界？”**

如果答案是否定的，直接删除该浅层包装：

* **拒绝传声筒包装（Shallow Pass-Through）**：如仅做字段镜像的冗余中间 struct、单行 `using` 伪装头文件、逐行转发下层方法的校验器壳。
* **拒绝假想接缝（Speculative Interface）**：只有一个实现类且无真实多态替换需求的纯虚接口与适配器，直接调用具体组件。
* **职责归位铁律**：
  * **通用编解码与文件/KV 原语归 `Core`**（如 `BinaryReader`、`Kv3Writer`、`FileSystem::collectFilesByExtension`）；
  * **Valve 格式解析与确定性转换算法归 `Domain`**（如 `SteamGameLocator`、`MapAssetScanner`、`VmtParser`、`Source1ModelParser`、`ParticleTranslator`）；
  * **多步导入/转换流水线与跨流水线资产协同归 `Workflow`**（如 `MultiSourceAssetReader`、`ArtifactRollbackTracker`、`ResourceCompileHelper`、`VtexAssetExporter` 及四大业务 Workflow）；
  * **宿主环境探测、共享租约、单飞并发控制、异步调度与 UI DTO 转换归 `Application`**（如 `AsyncTaskSlot`、`ImportServiceHelpers`）。

---

## 3. Single-Point Defense（单点契约防御）

每个安全与正确性不变式只在调用链的**权威边界防御一次**；上游与中间层直接透传参数或 `Core::Result<T>`，避免跨层重复防御造成的维护噪音与语义漂移。

| 防御维度 | 权威责任边界（唯一防御点） | 机制与契约 | 上游 / 中间层职责 |
| :--- | :--- | :--- | :--- |
| **异常屏障**<br/>(`Core::Error::ExecutionGuard`) | 1. 异步任务调度顶层：`AsyncTaskRunner`<br/>2. 对外暴露的同步顶层入口<br/>3. 会抛异常的底层/第三方库调用点：`Core::FileSystem`、抛异常 STL / 外部解析调用 | 将 `Core::Error::Exception`、`std::exception` 与未知异常统一转译为单层 `Core::Result<T>::failure`，并附加 `ExecutionContext`；Core 层零领域关键词猜词。 | 项目内部 `Result<T>` 纯函数之间直接透传 `Result<T>`（善用 `propagateNonSuccess<U>()` / `map()`），**不层层嵌套 `ExecutionGuard::guard`**。 |
| **路径安全**<br/>(Tier 1 + Tier 2) | **Tier 1 逻辑边界**：调用方使用 `baseDir.resolveBelow(relPath)` 组合相对路径（`weakly_canonical`，拦截 `..`、盘符冒号与 NTFS ADS 流）。<br/>**Tier 2 物理内核句柄边界**：底层写入/提取原语（`AtomicFile`、`FileSystem::copy/move/writeAll`、`Kv3Writer::writeToFile`、`PackArchive::extractEntryToFile`、`BspPackExtractor`、`ModelFbxWriter`、`ModelVmdlWriter`、`VpcfKv3Writer`、`ArtifactRollbackTracker`）接收 `expectedBaseDir`，打开文件句柄后执行 `verifyFileWithinBase`（Win32 `GetFinalPathNameByHandleW`）根除 TOCTOU 与 Junction 逃逸。 | 越界时底层原语立即安全清除残存文件并返回/抛出 `ErrorCode::InvalidPath`。 | 中间层透传 `expectedBaseDir` 给底层原语，**不在调用前重复手写 `isSubpathOf`**。 |
| **前置校验**<br/>(`isEmpty` / `isValid` / `exists` / `isCancelled`) | 实际消费该参数的最低层（通常是 `Domain` 函数或持有该资源的 `Workflow` 步骤）。 | 返回携带结构化 `ErrorCode` 与诊断信息的 `Core::Result<T>`。 | 上层直接透传下层返回的 `Core::Result<T>`，**不复制粘贴相同的 `if` 前置校验块**。 |

---

## 4. 跨层数据流与集成契约

### 4.1 UI ↔ Application DTO 数据流

```text
QML / UI 字符串与原始 URL (含 file://)
   ↓  MainController::toNativePath(s) / expandSourcePaths (委托 GameEnvironmentService)
Application 请求 DTO (如 MaterialConvertRequest / ModelImportRequest / ParticleImportRequest)
   ↓  ImportPrerequisiteService 校验环境、获取共享租约、确保 VpkIndex/cs2Index 就绪
   ↓  ImportServiceHelpers 解析搜索目标与清洗路径；AsyncTaskSlot 管理单飞并发与主线程信号
Workflow 流水线 → Workflow::Common (MultiSourceAssetReader / ArtifactRollbackTracker / ResourceCompileHelper)
   → Domain 规则与原生编解码引擎 → Core 原语
   ↓
Core::Result<T> → Application 结果 DTO → 主线程亲和性投递 (QueuedConnection) → UI 展示
```

### 4.2 日志数据流 (`TaskLogService`)

```text
Core::Logging::LogManager (TaskLoggingContext 8KB/50ms/Error 自动刷盘 + TaskFileSink::flushTask 单文件刷盘)
   ↓  私有 SinkBridge (接入创建/日志块/进度/终态 4 类事件，按 taskId 合批 + 双阶段 detach() 防 UAF)
Application::Logging::TaskLogService (UI 线程 33ms 帧合批，首帧/创建/终态直通 + 单锁 taskInfo 快照)
   ↓  taskUpdatesReceived(subscriptionId, QVector<TaskLogUpdate>)
UI::ViewModels::LogViewModel (直继承 QAbstractListModel，驱动 LogMessageListModel[deque/5000行上限] 与 toolTaskUpdated 事件推送)
```

UI 仅通过 `TaskLogService` 与 `TaskLogDTOs` 消费日志，无任何 `Core/Logging/*` 头文件依赖；`ToolLogWindow` 通过 `LogViewModel::toolTaskUpdated` 事件驱动刷新（零轮询）。

### 4.3 外部工具子任务流 (`TaskLoggingContext::createToolSubTask`)

`Domain::Tool`（`ResourceCompilerTool`、`ResourceInfoTool` 及保留封装 `Source1ImportTool`）不直接依赖 `LogManager::instance()`，一律通过传入的 `TaskLoggingContext*` 派生隐藏工具子任务：

```text
Workflow::Common::ImportContext (持有父阶段 TaskLoggingContext*)
   ↓  Workflow 批量编译统一经 ResourceCompileHelper::compileBatch
Domain::Tool (ResourceCompilerTool / ResourceInfoTool)
   ├── taskCtx->createToolSubTask(fullCommandLine, assetBaseName)  // 父任务记录 [EXEC]，工具日志独立落盘
   ├── Core::Process::ProcessRunner::run(...)                      // onStdOutLine/onStdErrLine -> logExternalToolOutput
   └── childTask->finishToolSubTask / failToolSubTask / cancelToolSubTask
```

多文件批量编译（>1 个输入文件）时，`ResourceCompilerTool` 自适应使用 `Core::Temp::TempFile` 生成 `-filelist` 清单，规避 Windows 命令行长度限制。

### 4.4 多源资产读取、共享池与租约协同流

* **共享租约与前置服务**：组合根 `src/Main.cpp` 创建单一 `std::shared_ptr<VpkSignatureLeaseService>` 与 `std::shared_ptr<VpkIndexService>`，注入 `GameEnvironmentService`、`GameViewModel` 与共享 `ImportPrerequisiteService`（再注入 `MaterialConvertService`、`ModelImportService`、`ParticleImportService`），保证 UI 状态监控与导入前置独占锁定共享同一租约与索引缓存。
* **单包 SHA-256 内容寻址 VPK 索引**：`VpkIndexService` 经 `GameInstallationResolver::resolveIndexCategory` 按游戏分类（已知游戏用短标识 `cs2`/`csgo`/`css` 等，Custom 模组自动拼接清洗后的 `gameinfo` 游戏名如 `custom_<game_slug>`）持久化单包不可变快照 `VpkArchiveIndex`（`<AppDir>/data/indices/<category>/<sha256>.vpkidx`，经 `AtomicFile` 原子落盘并校对头哈希）；命中内存或磁盘缓存时跳过 `PackArchive::open`，仅对未命中/损坏包重建，再经 `VpkIndex::compose` 合并。
* **统一多源内存读取 (`MultiSourceAssetReader`) 与零开包定位**：Material / Model / Particle 流水线统一通过 `Workflow::Common::MultiSourceAssetReader` 按优先级读取资产：
  `直接路径覆盖 (directAssetOverrides) → 同级目录 (siblingDir) → 本地/虚拟搜索根 (localSearchRoots / virtualMaterialRoots) → 额外归档包 (extraPackArchives，如源 BSP Pakfile，带坏包记忆) → Source 1 SearchTargets + VpkIndex O(1) 零开包定位（可选 CS2 原生去重）`；
  全程共享单一 `PackArchivePool`，仅在真正需要读取字节时才打开命中的归档。落盘提取场景则由 `AssetExtractor` 复用同一 `PackArchivePool` 并透传 `expectedBaseDir`。
