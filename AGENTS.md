# CS2 Map Importer — Agent 开发契约

将 Source 1 游戏资产（地图、模型、材质/纹理、粒子、音景等）导入 Counter-Strike 2 的 **Windows 桌面 GUI** 应用程序。

## 1. 上下文索引 (Context Pointers)

处理对应分支任务前，先读取权威参考文档：

| 触发分支 / 任务场景 | 目标文档 | 核心内容 |
| :--- | :--- | :--- |
| **Reuse-First（编写任何解析器、写入器、路径/文件工具、资产读取、回滚、编译、Workflow、异步 Service 或 QML 组件前必读）** | [`agents/INDEX.md`](agents/INDEX.md) | 全局文档索引与按需求反查表（含精确头文件路径），直达 `agents/api/` 下高频范式与各业务域详细接口。 |
| **架构分层、CMake 物理隔离、深模块边界与单点防御位置** | [`ARCHITECTURE.md`](ARCHITECTURE.md) | 五层垂直架构、CMake `PRIVATE` 隔离、**Deep Module** 与 **Deletion Test**、**Single-Point Defense** 对照表、跨层数据流。 |
| **异步任务调度、`AsyncTaskSlot`、错误诊断、日志与外部 CLI 工具子任务** | [`agents/async/async-error-handling.md`](agents/async/async-error-handling.md) | **Three-Plane Task**、`AsyncTaskSlot` 单飞并发槽、三层诊断、`ExecutionGuard` 单点屏障、终态冲突仲裁矩阵、`createToolSubTask` 绑定。 |
| **PR/代码架构审查、重构演进路线与红线异味自查** | [`agents/review/architecture-review.md`](agents/review/architecture-review.md) | 模块迁移状态表、演进路线图、Reuse-First / Deep Module / Single-Point Defense 审查清单与红线异味。 |
| **Qt C++ / QML / UI 通用规范** | `third_party/agent-skills/skills/` | Qt/QML 编码与审查通用技能。 |

---

## 2. 已有共享设施速查 (Reuse-First)

新增代码前先对照下表复用现有深模块，再读 [`agents/INDEX.md`](agents/INDEX.md) 与 [`agents/api/recipes.md`](agents/api/recipes.md) 获取精确头文件、签名与组合范式：

* **Core (`src/Core/`)**：`BinarySpanReader` / `BinaryReader`（二进制读取与 float16 解码）、`KeyValuesLexer/Reader/Writer`（VDF / VMF / VMT 三方言）、`Kv3Document` / `Kv3Writer`（KV3 DOM、格式化与原子写盘）、`Result<T>`（含 `propagateNonSuccess<U>()` 与 `map()`）、`FilesystemPath`（Tier 1 `resolveBelow` + Tier 2 `verifyFileWithinBase`）、`PathUtils`（`normalizeSearchRoot` / `sanitizeIdentifier`）、`FileSystem`（含 `collectFilesByExtension`）、`AtomicFile`、`Sha256`、`TempFile` / `TempDirectory`、`ProcessRunner`。
* **Domain (`src/Domain/`)**：全进程内原生 C++20 实现——`AssetPath`（`normalizeAssetRelativePath` / `normalizeRelativePath` / `replaceExtension`）、`AssetLocateStrategy`、`MapAssetScanner`（VMF/BSP 材质、天空盒、模型、粒子扫描）、`BspDecompiler`、`PackArchive` / `PackArchivePool` / `VpkIndex` / `BspPackExtractor`（内部共享 `BspHeader.h` / `ZlibHelper.h` / `Lzma1Decoder`）、`VmtParser`（含递归 Patch 展平与 legacy VMAT 解析）/ `MaterialTranslator` / `MaterialProxyCompiler` / `MaterialTextureSynthesizer` / `VtexBuilder` / `VtfCodec` / `TgaCodec` / `TextureIO` / `ColorSpace` / `SkyboxCubeBuilder` / `TextureProcess`、`Source1ModelParser` / `Cs2CharacterSkeletonLoader` / `CharacterRigRetargeter` / `ModelFbxWriter` / `ModelVmdlWriter`（内部共享 `ModelMath.h`）、`DmxBinaryReader` / `PcfParser` / `ParticleOperatorCatalog` / `ParticleTranslator`（PCF→vpcf66）/ `VpcfKv3Writer`、`SoundscapeParser` / `SoundEventKv3Writer`、`GameRegistry` / `GameInstallationResolver` / `SteamGameLocator`、`Cs2PathLayout` / `ResourceCompilerTool` / `ResourceInfoTool`。
* **Workflow (`src/Workflow/`)**：通用流水线设施 `ImportContext`、`MultiSourceAssetReader`（统一多源内存读取：直连覆盖 → 同级目录 → 本地/虚拟根 → 额外 BSP → S1 目标/VPK 索引/CS2 原生去重）、`ArtifactRollbackTracker`（跨 content/game 双目录逆序回滚）、`ResourceCompileHelper`（批量编译）、`VtexAssetExporter`（VTF→PNG/MKS/VTEX）、`AssetLocator` / `AssetExtractor`、`BspDecompileWorkflow` / `BspEmbeddedExtractor` / `VtfExtractor`；已落地业务流水线：`MaterialConvertWorkflow`、`ModelImportWorkflow`、`ParticleImportWorkflow`、`SoundscapeConvertWorkflow`。
* **Application (`src/Application/`)**：`AsyncTaskRunner`、`AsyncTaskSlot`（单飞异步 QObject 服务状态槽，替代手写 `weak_from_this` + `atomic` + `qScopeGuard` + `QueuedConnection`）、`ImportPrerequisiteService`、`Common::Internal::ImportServiceHelpers`（`runMapBatchScan`、`resolveSearchTargets`、`collectMapsSearchDirs`、`cleanLocalPathList`）、`GameEnvironmentService`（`cleanPath`、`expandSourcePaths`）、`VpkIndexService`、`VpkSignatureLeaseService`、`TaskLogService`；业务门面：`MaterialConvertService`、`ModelImportService`、`ParticleImportService`、`SoundscapeConvertService`。
* **UI / QML (`src/UI/`, `src/qml/`)**：`MainController`（统一 `isBusy`、`toNativePath(s)`、`expandSourcePaths`）、`GameViewModel`、`LogViewModel`；共享 QML 组件 `SourceFileListBox`（内置 `bspSourceMap` / 文件夹展开 / Map 按钮）、`OptionsGroupBox`、`ImportActionBar`、`GameSelectorBox`、`StyledCheckBox`。

---

## 3. 技术栈与平台不变式

* **语言与框架**：C++20、Qt 6.8+、现代 CMake 3.28+、QML / Qt Quick Controls 2 (Fusion)。
* **仅限 Windows**：根 `CMakeLists.txt` 强制 `WIN32` 并全局注入 `NOMINMAX WIN32_LEAN_AND_MEAN`；保持纯 Windows 实现，不引入非 Windows 平台宏或条件分支。
* **国际化 (i18n)**：英文为源语言，`translations/cs2importer_zh_CN.ts` 由主目标 `cs2importer` 的 `qt_add_translations` 提取；`src/Main.cpp` 按 `QLocale::system()` 自动加载 `.qm`（非中文回退英文）。

---

## 4. 五层单向依赖规则

依赖流向严格单向，CMake `PRIVATE` 链接从编译期强制隔离：

```text
Presentation / UI  ──▶  Application  ──▶  Workflow  ──▶  Domain  ──▶  Core
                             └───────────────┴─────────────────────────┘
```

* **UI (`src/UI/`, `src/qml/`)** 仅依赖 **Application** 门面与 DTO（日志唯一通道为 `Application::Logging::TaskLogService`）。
* **Application (`src/Application/`)** 编排 Workflow、Domain 与 Core；`cs2importer_application` 将 `Workflow` 与 `Domain` 设为 `PRIVATE` 链接，防止底层头文件泄漏至 UI。
* **Workflow (`src/Workflow/`)** 编排多步骤导入/转换流水线，仅依赖 Domain 与 Core。
* **Domain (`src/Domain/`)** 承载 Valve/Source 业务规则与格式解析，仅依赖 Core，保持确定性且不自行裸建线程。
* **Core (`src/Core/`)** 为通用无业务基础设施，可脱离本项目独立复用。
* `src/Legacy/` 未接入构建，仅作迁移参照，新代码不依赖 Legacy。

---

## 5. 三大核心设计准则 (Leading Words)

1. **Deep Module（深模块）**：
   * 追求窄接口、厚实现；所有新增或保留的包装类、中间模型与虚接口必须通过 **Deletion Test（删除测试）**——若删除后未丢失真实不变式或边界，直接移除。
   * 职责归位：多步导入/转换流水线归 `Workflow`；Valve 格式与 VDF/ACF/GameInfo/VMT/MDL/PCF/BSP 解析归 `Domain`；异步调度、共享租约、索引缓存与 UI DTO 转换归 `Application`。
2. **Single-Point Defense（单点契约防御）**：
   * **异常屏障**：`Core::Error::ExecutionGuard` 仅驻守异步任务顶层（`AsyncTaskRunner`）、对外同步入口及会抛异常的底层/第三方库调用点；内部 `Core::Result<T>` 函数链直接透传结果（可用 `propagateNonSuccess<U>()` / `map()`），不嵌套守卫。
   * **路径安全**：调用方通过 `FilesystemPath::resolveBelow` 组合相对路径，并向底层 I/O 原语（`AtomicFile`、`FileSystem::copy/move`、`Kv3Writer::writeToFile`、`PackArchive::extractEntryToFile`、`BspPackExtractor`、`ModelFbxWriter`、`ModelVmdlWriter`、`VpcfKv3Writer`）传递 `expectedBaseDir` 执行内核句柄校验（`verifyFileWithinBase`）；中间层不重复手写 `isSubpathOf`。
   * **前置校验**：路径/参数有效性检查由实际消费层单点完成，上层直接透传 `Core::Result<T>`。
3. **Three-Plane Task（三平面任务）**：
   * 阻塞操作一律由 Application 经 `AsyncTaskRunner` 调度至 Worker 线程执行，单飞异步服务复用 `AsyncTaskSlot` 保障共享所有权、并发互斥与主线程亲和性信号发射（`QueuedConnection`）。
   * 用户可见导入/转换流程走 `runWorkflowTask` / `runTask`（进 UI 任务树）；环境检测、校验、地图资产扫描、索引预热等后台任务走 `runSystemTask`（`SystemTaskLog`，`taskId=0`）；业务结果一律返回单层 `Core::Result<T>`。
   * 资产解析、格式转换（VMT→VMAT、MDL→FBX/VMDL、PCF→VPCF66、Soundscape→KV3、BSP 反编译、VPK/BSP 解包、VTF/TGA 编解码）全部使用进程内原生 C++20 实现（Deflate 复用 `Qt6::ZlibPrivate`）。外部 CLI 工具仅通过 `Domain::Tool`（`ResourceCompilerTool`、`ResourceInfoTool`；`Source1ImportTool` 仅作保留封装）经 `Core::Process::ProcessRunner` + `taskCtx->createToolSubTask(...)` 执行；Workflow 批量编译统一调用 `Workflow::Common::ResourceCompileHelper::compileBatch`。

---

## 6. 编码、i18n 与测试契约

* **命名与 Qt 规范**：类型/枚举用 `PascalCase`（枚举显式指定 `: int` 并保留末项尾随逗号）；函数/变量用 `camelCase`；纯属性访问器遵循 Qt 风格不加 `get` 前缀；Qt Model 的 `roleNames()` 使用局部 `static const QHash<int, QByteArray>`；只读容器访问器返回 `const QVector<T>&`；含 `Q_ASSERT` 的函数不标 `noexcept`；`third_party/` 依赖由最底层消费者 `PRIVATE` 链接。
* **i18n 创建处翻译**：面向用户的文案（`Result::message()`、`Error::message()`、任务日志摘要、对话框、QML `qsTr()`）在创建处翻译——QObject 类用 `tr()`，非 QObject 类用 `QCoreApplication::translate("<类名>", "...")`，字符串表用 `QT_TRANSLATE_NOOP`。`Error::details()`、路径、CLI 参数、外部工具原始输出、`debug()`/`sysLog` 与游戏产品名保持英文原文。
* **零常驻测试（Ephemeral Tests）**：仓库不维护常驻 `tests/` 目录或 CTest 配置。验证或排错时按需创建 `test_tmp_*` 临时单任务测试，**任务完成前必须彻底删除测试源码与临时 CMake 配置**。

---

## 7. 构建与翻译指令

```powershell
# 配置与调试构建 (Preset)
cmake --preset windows-debug
cmake --build --preset windows-debug

# 同步提取中文翻译 (.ts)
cmake --build build/windows-debug --target update_translations

# Release 构建
cmake -B build -S .
cmake --build build --config Release
```
