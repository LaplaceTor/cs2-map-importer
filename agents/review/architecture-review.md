# CS2 Map Importer — 架构审查与重构演进指南

> 返回总索引：[`../INDEX.md`](../INDEX.md)。配合根目录 [`ARCHITECTURE.md`](../../ARCHITECTURE.md) 使用，用于指导 PR 架构审查、演进路线规划、Reuse-First 防重复造轮子核验与深模块合规检查。

---

## 1. 模块迁移与落地状态对照表

| 既有 / 遗留组件 | 目标分层 | 目标路径 | 核心职责与落地状态 |
| :--- | :--- | :--- | :--- |
| 通用二进制/KV3/文件扫描原语 | `Core::Binary`, `Core::KeyValues`, `Core::FileSystem`, `Core::Result` | `src/Core/` | `BinaryReader`/`BinarySpanReader`、`Kv3Document`/`Kv3Writer`、`KeyValues` VMT 方言、`FileSystem::collectFilesByExtension`、`PathUtils`、`Result::propagateNonSuccess/map`、`ExecutionGuard`、`FilesystemPath` Tier 1/2。[已落地] |
| `Miscellaneous::RunCommandSync`, `PROGRAM_*` | `Domain::Tool` | `src/Domain/Tool/` | `Cs2PathLayout`、`ResourceCompilerTool`（自适应 `-filelist` + 通用 `compiledAssetPaths`）、`ResourceInfoTool`（提取 CS2 官方骨架 DATA 块）、`*LogParser`、`ToolErrors`；`Source1ImportTool` 保留但不用于新流水线。[已落地] |
| `VmfBspProcess` | `Domain::Bsp` + `Domain::Map` + `Workflow::Common` / `Domain::Vmf` | `src/Domain/Bsp/`, `src/Domain/Map/`, `src/Workflow/Common/` | 原生 C++20 `BspDecompiler` + `BspDecompileWorkflow` 及 `MapAssetScanner`（VMF/BSP 材质/天空盒/模型/BSP 粒子扫描）[已落地]；`Domain::Vmf` VMF 后处理 [规划中]。 |
| `MaterialFix`, `3dskyboxfix`, 材质管线 | `Domain::Material` + `Workflow::Material` + `Application::Material` | 对应目录 | `VmtParser`（含递归 Patch 展平与 legacy VMAT 升级）、`MaterialTranslator`、`MaterialProxyCompiler`、`MaterialTextureSynthesizer`、`VtexBuilder`、`VtfCodec`、`TgaCodec`、`TextureIO`、`ColorSpace`、`SkyboxCubeBuilder`、`TextureProcess`；`MaterialConvertWorkflow`（三轨转换）；`MaterialConvertService`（含地图扫描与本地 VMAT 预过滤）。[已落地] |
| `ModelImporter` / `cs_mdl_import` | `Domain::Model` + `Workflow::Model` + `Application::Model` | 对应目录 | 原生 C++20 `Source1ModelParser`、`Cs2CharacterSkeletonLoader`（经 `ResourceInfoTool`）、`CharacterRigRetargeter`、`ModelFbxWriter`（Binary FBX 7.4）、`ModelVmdlWriter`（modeldoc41）、`Internal::ModelMath`；`ModelImportWorkflow`（7 阶段含关联 PBR 材质）；`ModelImportService`（含地图模型扫描）。[已落地] |
| `ParticleImporter` | `Domain::Particle` + `Workflow::Particle` + `Application::Particle` | 对应目录 | 全原生 C++20 `DmxBinaryReader`、`PcfParser`、`ParticleOperatorCatalog`、`ParticleTranslator`（PCF→vpcf66 bv=12）、`VpcfKv3Writer`（零 `source1import.exe`）；`ParticleImportWorkflow`（支持跨 PCF 闭包、纹理/模型联动与 BSP 粒子相对路径）；`ParticleImportService`（含 `scanMapParticlesAsync`）。[已落地] |
| `SoundscapeImport` | `Domain::Audio` + `Workflow::Soundscape` + `Application::Soundscape` | 对应目录 | `SoundscapeParser`、`SoundscapeToSoundEventConverter`、`SoundEventKv3Writer`（复用 `Kv3Writer`）；`SoundscapeConvertWorkflow`；无状态静态门面 `SoundscapeConvertService`。[已落地] |
| `FileExtractFromVPK` 与跨包盲猜解包 | `Domain::Package` + `Domain::Asset` + `Workflow::Common` + `Application::Package` | 对应目录 | `PackArchive`、`PackArchivePool`、`BspPackExtractor`、`VpkIndex`/`VpkArchiveIndex`/`VpkIndexBuilder`（内部共享 `BspHeader.h`/`ZlibHelper.h`/`Lzma1Decoder`）；`AssetPath`（规范化与后缀替换）、`AssetLocateStrategy`；`MultiSourceAssetReader`、`ArtifactRollbackTracker`、`ResourceCompileHelper`、`VtexAssetExporter`、`AssetLocator`/`AssetExtractor`；`VpkIndexService`。[已落地] |
| `Miscellaneous::ParseGameInfo`, Steam 检测与租约 | `Domain::Game` + `Application::Environment` + `Application::Common` | 对应目录 | `SteamGameLocator`、`GameRegistry`、`GameInstallationResolver`（含 `resolveIndexCategory`、`resolve*VpkTargets`、`listSource2Addons`）；`GameEnvironmentService`（含 `cleanPath`/`expandSourcePaths`）、共享 `VpkSignatureLeaseService`、`ImportPrerequisiteService`、`Internal::ImportServiceHelpers`。[已落地] |
| 异步调度与日志通道 | `Application::Async` + `Application::Logging` | 对应目录 | `AsyncTaskRunner`、`AsyncTaskSlot`、`TaskHandle`、`SystemTaskLog`；`TaskLogService` + `TaskLogDTOs`（双阶段 `detach()`）。[已落地] |
| `MapImporter` | `Workflow::Map` + `Application::Map` | `src/Workflow/Map/`, `src/Application/Map/` | 完整地图 `BSP/VMF → 资产协同 → VMAP 编译` 流水线。[规划中] |
| `Ui::CheckForUpdate` / `LoadFromCfg` | `Application::Update` / `Application::Config` | 对应目录 | 自动更新检测与配置持久化。[规划中] |
| `Ui.h/.cpp` & QML | `UI` | `src/UI/`, `src/qml/` | `MainController`（统一 `isBusy`、原生路径与扫描/导入派发）、`GameViewModel`、`LogViewModel`；共享头栏与 4 Tab（`MapTab`/`ModelTab`/`ParticleTab`/`MaterialTab`）及共享组件（`SourceFileListBox`/`OptionsGroupBox`/`ImportActionBar`/`GameSelectorBox`/`StyledCheckBox`）。[基本落地，待接入 MapImporter] |

---

## 2. 重构演进路线图

1. **Stage 1 — Core 基础设施**（已完成）：`BinaryReader`、`Kv3Document`/`Kv3Writer`、`KeyValues`（VDF/VMF/VMT）、`ExecutionGuard`、`Result`（`propagateNonSuccess`/`map`）、`FilesystemPath` Tier 1/2、`PathUtils`、`AtomicFile`、`FileSystem`（含 `collectFilesByExtension`）、`Sha256`、`TempFile`、`TaskLoggingContext::createToolSubTask`、`CancellationToken`。
2. **Stage 2 — Domain 领域原生引擎**（已完成）：`Game`、`Asset`、`Bsp`、`Map`、`Package`、`Material`、`Model`、`Particle`、`Audio`、`Tool` 十大子域全部以原生 C++20 落地。
3. **Stage 3 — Workflow 共享基座与业务流水线**（接近完成）：`Workflow::Common`（`ImportContext`、`MultiSourceAssetReader`、`ArtifactRollbackTracker`、`ResourceCompileHelper`、`VtexAssetExporter`、`AssetLocator`/`AssetExtractor`、`BspDecompileWorkflow`/`BspEmbeddedExtractor`/`VtfExtractor`）及 `Material` / `Model` / `Particle` / `Soundscape` 四大流水线已落地；待推进：`Domain::Vmf`、`Workflow::Map`。
4. **Stage 4 — Application 服务与物理隔离**（接近完成）：CMake `PRIVATE` 隔离、`AsyncTaskRunner`、`AsyncTaskSlot`、`ImportServiceHelpers`、`TaskLogService`、`VpkIndexService`、`ImportPrerequisiteService`、`GameEnvironmentService` 及 4 大业务门面已落地；待补齐：`ConfigService`、`UpdateService`、`MapImportService`。
5. **Stage 5 — MapImporter 整合与 UI 收官**（进行中）：4 Tab 与共享 QML 组件、统一 `MainController::isBusy` 已落地；待接入 `Workflow::Map`。

---

## 3. 架构变更前决策准则

修改代码前先确认：
1. **Reuse-First**：先对照 [`../INDEX.md`](../INDEX.md) 确认是否已有对应基础原语、领域引擎、工作流基座、并发槽位或 QML 组件可直接复用。
2. **归属层级**：不违反依赖拓扑图的前提下，能实现该职责的最低层是哪一层？
3. **删除测试（Deletion Test）**：新增的包装类、中间结构体或虚接口是否承载真实不变式或边界，而非浅层透传？
4. **单点防御（Single-Point Defense）**：异常屏障、路径安全校验与前置检查是否仅在权威边界执行一次？
5. **依赖与线程**：CMake 与 include 是否保持单向？阻塞 I/O 是否在 Worker 线程执行？

推荐实现顺序：`查阅 agents/INDEX.md → 底层契约 → Domain/Core → Workflow → Application 门面 → UI 连接 → 临时自测并清理 → 验证 include 与 CMake 依赖`。

---

## 4. 强制架构审查清单 (Architecture Review Checklist)

### 4.1 Reuse-First（防重复造轮子）
* [ ] 二进制读取与 float16 解码复用 `Core::Binary::BinaryReader` / `BinarySpanReader`（无手写偏移 `memcpy` 或位拼装）。
* [ ] KV1/VDF/VMF/VMT 读写复用 `Core::KeyValues` 对应方言；KV3 生成、字符串转义与原子写盘复用 `Core::KeyValues::Kv3Document` / `Kv3Writer`。
* [ ] `Core::Result<T>` 跨类型非成功透传与值转换复用 `propagateNonSuccess<U>()` 与 `map()`；递归扩展名文件收集复用 `FileSystem::collectFilesByExtension`。
* [ ] Valve 相对路径清洗与后缀替换复用 `Domain::Asset::AssetPath::normalizeAssetRelativePath` / `normalizeRelativePath` / `replaceExtension`；CS2 目录与工具路径复用 `Domain::Tool::Cs2PathLayout`。
* [ ] Domain 内部共享原语直接复用：`Domain/Package/Internal/`（`BspHeader.h`、`ZlibHelper.h`、`Lzma1Decoder.h`）、`Domain/Material/ColorSpace.h`、`Domain/Model/Internal/ModelMath.h`。
* [ ] Workflow 复用 `Workflow::Common` 基座：`MultiSourceAssetReader`（多源内存读）、`ArtifactRollbackTracker`（双目录逆序回滚）、`ResourceCompileHelper::compileBatch`（批量编译）、`VtexAssetExporter`（VTF→PNG/MKS/VTEX）。
* [ ] Application 异步服务复用 `AsyncTaskSlot` 管理单飞并发与主线程信号，多地图批量扫描与搜索目标解析复用 `Application::Common::Internal::ImportServiceHelpers`。
* [ ] QML Tab 复用 `SourceFileListBox`、`OptionsGroupBox`、`ImportActionBar`、`StyledCheckBox`，不复制文件列表或 Start/Stop 按钮样板。

### 4.2 职责归属与 Deep Module（深模块）
* [ ] 无未通过 **Deletion Test** 的浅层传声筒包装类、单行 `using` 伪装头文件或跨层镜像结构体。
* [ ] 无仅有一个实现类且无多态替换需求的假想纯虚接口与适配器。
* [ ] 多步骤导入/转换流水线归属 `Workflow`（不在 `Application` 服务中直接编排文件扫描、解析与批量写入）。
* [ ] Valve 格式解析（VDF/ACF/GameInfo/VMT/MDL/PCF/BSP/VMF）归属 `Domain`。
* [ ] UI 不含业务路径清洗（`file://` URL 解析）或游戏类型分支判断，均经 `MainController` → `Application` 处理。

### 4.3 Single-Point Defense（单点契约防御）
* [ ] **异常屏障**：`Core::Error::ExecutionGuard::guard` 仅出现在 `AsyncTaskRunner`、对外同步入口及会抛异常的底层/第三方库调用点；内部 `Core::Result<T>` 函数之间无嵌套 `ExecutionGuard` 或自定义 `runGuarded`。
* [ ] **路径安全**：调用方经 `baseDir.resolveBelow(relPath)` 组合相对路径并透传 `expectedBaseDir` 给底层 I/O 原语（`AtomicFile`、`FileSystem::copy/move/writeAll`、`Kv3Writer::writeToFile`、`PackArchive::extractEntryToFile`、`BspPackExtractor`、`ModelFbxWriter`、`ModelVmdlWriter`、`VpcfKv3Writer`、`ArtifactRollbackTracker`）；中间层无重复 `isSubpathOf` 检查。
* [ ] **前置校验**：`isEmpty()` / `isValid()` / `exists()` / `isCancelled()` 仅由实际消费层单点校验，上层直接透传 `Core::Result<T>`。

### 4.4 依赖关系图与 CMake 物理隔离
* [ ] 未引入任何向上逆向 include 或 CMake 反向链接。
* [ ] `cs2importer_application` 保持以 `PRIVATE` 链接 `cs2importer_workflow` 与 `cs2importer_domain`；Application 公共头文件对底层类型使用前置声明。
* [ ] `src/UI/` 未链接 `Domain`/`Workflow`/`Core`，未 include `Core/Logging/*` 或 `Core/FileSystem/*`。
* [ ] `Workflow` 不依赖 `Application` / `UI`；`Domain` 不依赖 `Workflow` / `Application` / `UI`。

### 4.5 运行时、集成边界与并发安全
* [ ] 阻塞性 I/O 绝不在 UI 线程执行；`Domain` 不裸建 `std::thread`。
* [ ] 新资产导入流程采用进程内原生 C++20 实现，不新增对 `source1import.exe` 的调用；外部 CLI（`resourcecompiler.exe`、`resourceinfo.exe`）统一经 `Domain::Tool` + `Core::Process` + `taskCtx->createToolSubTask(...)` 执行，不 include `LogManager.h` 或直调 `LogManager::instance()`。
* [ ] 共享资源（`VpkSignatureLeaseService`、`VpkIndexService`、`ImportPrerequisiteService`）由 `src/Main.cpp` 创建单一 `std::shared_ptr` 注入全部协作服务；关闭时 `MainController::cancelAllOperations()` 取消全部导入与扫描操作。
* [ ] 跨模块 Sink 桥接（`TaskLogService::SinkBridge`）实现双阶段 `detach()` 协议；无状态转换门面（`SoundscapeConvertService`）声明为静态纯函数并返回 `TaskHandle`。

### 4.6 编码、i18n 与临时测试契约
* [ ] 纯属性访问器无 `get` 前缀；Qt Model `roleNames()` 使用局部 `static const QHash`；容器只读访问器返回 `const QVector<T>&`；枚举显式 `: int` + 尾随逗号；含 `Q_ASSERT` 的函数不标 `noexcept`。
* [ ] `Core::Error::ExecutionGuard` 零领域关键词猜词；`AssetLocator::exists()` 高保真返回 `Core::Result<bool>`。
* [ ] 用户可见文案在创建处包裹 `tr()` / `QCoreApplication::translate("<类名>", ...)`；`details()` 与工具原始输出保持英文。
* [ ] 任务完成前已彻底删除 `test_tmp_*` 临时测试源码及任何临时 CMake 修改，主干零常驻测试残留。

---

## 5. 架构红线异味清单 (必须重构)

发现以下任一模式时立即重构：

```text
[重复造轮子违例]
- 手写二进制字节/float16 解析 → 复用 Core::Binary::BinaryReader / BinarySpanReader
- 手写 KV3 文本拼接/转义/原子写盘 → 复用 Core::KeyValues::Kv3Document / Kv3Writer
- 手写 Valve 相对路径清洗或扩展名替换 → 复用 Domain::Asset::AssetPath::normalizeAssetRelativePath / replaceExtension
- 手写目录递归按扩展名扫描 → 复用 Core::FileSystem::FileSystem::collectFilesByExtension
- 在 Workflow 中重复手写多源读取/坏 BSP 记忆、双目录回滚、批量编译或 VTF→VTEX → 复用 Workflow::Common::MultiSourceAssetReader / ArtifactRollbackTracker / ResourceCompileHelper / VtexAssetExporter
- 在 Application 服务中手写 weak_from_this+atomic+qScopeGuard+QueuedConnection 或多地图扫描循环 → 复用 AsyncTaskSlot 与 ImportServiceHelpers::runMapBatchScan
- 在 QML Tab 中复制文件列表/BSP 来源追踪/选项框/Start-Stop 栏 → 复用 SourceFileListBox / OptionsGroupBox / ImportActionBar
- 新导入功能重新调用 source1import.exe 或手写外部 CLI → 走进程内原生 C++20 实现

[深模块与单点防御违例]
- 浅层传声筒包装类 / 镜像结构体 / 单行 using 伪装头文件（未通过 Deletion Test）
- 仅有一个实现类的假想纯虚接口与适配器
- 内部 Result<T> 函数链层层嵌套 ExecutionGuard::guard 或自定义 runGuarded
- 中间层在调用 expectedBaseDir 保护的底层原语前重复手写 isSubpathOf
- 相邻层逐行复制相同的 isEmpty / isValid / exists 前置 if 校验块
- 在 Application 层直接编写多步骤导入/转换流水线（应归位至 Workflow）
- 在 Application 层直接操纵 Core::KeyValues 解析 Valve 配置（应下沉至 Domain）

[分层、并发与规范违例]
- UI/ViewModel → Domain / Workflow / Core::FileSystem / Core::KeyValues / Core::Process / Core::Logging
- UI/Controller → 手写 file:// URL 清洗、游戏类型判断、遗漏 cancelAllOperations 取消分支
- Domain::Tool → #include "Core/Logging/LogManager.h" 或直调 LogManager::instance()
- Domain → 裸建 std::thread / 弹窗 / 依赖 Application 或 UI
- Workflow → 依赖 Application 或 UI / 定位与提取各自新建 PackArchivePool 重复开包
- 任何业务文件 → QProcess / system() / 全局静态 Logger / 盲目遍历 VPK 撞库
- Core 层 → 按异常文本关键词猜词推断 Valve 领域错误码
- 异步服务 → 绕过 PassKey/shared_ptr 构造、Worker 线程直接 emit UI 信号、回调空 catch (...) {}
- Sink 桥接 → 析构未执行双阶段 detach() 导致并发 UAF
- Qt/i18n/测试 → roleNames 动态构造 QHash / getter 带 get 前缀 / Q_ASSERT 函数标 noexcept / 硬编码用户文案 / 残留临时测试
```
