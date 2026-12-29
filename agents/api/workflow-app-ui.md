# Workflow、Application 与 UI/QML API 字典

> 返回总索引：[`../INDEX.md`](../INDEX.md)。本页覆盖 `Workflow`、`Application` 与 `UI / QML` 全部模块、选项/DTO 与组件契约。

---

## 1. Workflow 层 (`cs2importer_workflow`, `src/Workflow/`)

仅依赖 `Domain` 与 `Core`，不感知 `Application` / `UI`。

### 1.1 `Workflow::Common`（跨流水线共享基座，优先复用）
* `ImportContext` (`Workflow/Common/ImportContext.h`)：组合 `TaskLoggingContext*` 与 `CancellationToken`，提供 `isCancelled()`、`token()`、`checkCancelled()`、`info`/`warning`/`error`、`updateProgress`/`updateCurrentMessage`、`flush()`、`taskId()`、`runStep(stepName, progress, fn)`（步骤完成后推进进度）。
* `MultiSourceAssetReader` (`Workflow/Common/MultiSourceAssetReader.h`)：按优先级统一内存读：
  `directOverride/directAssetOverrides → siblingDir → localSearchRoots/virtualMaterialRoots → extraPackArchives（带坏包记忆）→ searchTargets + vpkIndex（可选 cs2Index 原生去重）`；共享 `PackArchivePool&`，提供 `locateAndRead`、`readBytes`、`exists`。
* `ArtifactRollbackTracker` (`Workflow/Common/ArtifactRollbackTracker.h`)：构造接收 `(contentAddonDir, gameAddonDir = {})`，通过 `recordCreatedFile`、`addCompilableFile` 追踪新建产物，失败/取消时 `rollback(context, extraCompiledGameFiles)` 按创建逆序双目录安全清理。
* `ResourceCompileHelper` (`Workflow/Common/ResourceCompileHelper.h`)：`compileBatch(ResourceCompileRequest, ImportContext)` 统一批量调用 `resourcecompiler.exe` 并自动对接 `ImportContext::runStep`。
* `VtexAssetExporter` (`Workflow/Common/VtexAssetExporter.h`)：`exportFromVtfBytes(VtexExportRequest, token) → Result<VtexExportOutput>`，统一处理子矩形裁剪、`VTF_RSRC_SHEET` 图集（`.mks`）、多帧动画、单帧 Sprite 与法线图，输出 `generatedFiles` 与 `newlyCreatedFiles`。
* `AssetLocator` & `AssetExtractor` (`AssetLocator.h`, `AssetExtractor.h`)：高保真定位（`exists()` 返回 `Result<bool>`）与落盘提取（支持 `companionExtensions`、单池共享与 `expectedBaseDir` 透传）。
* `BspDecompileWorkflow` / `BspEmbeddedExtractor` / `VtfExtractor` (`Workflow/Common/`).

### 1.2 业务导入/转换流水线
* `MaterialConvertWorkflow` (`Workflow/Material/MaterialConvertWorkflow.h`, `MaterialConvertOptions.h`)：三轨转换（普通 VMT + legacy VMAT 升级 / 显式 Sprite `.vtex` / 3D 天空盒）+ 单批编译 + 回滚。
* `ModelImportWorkflow` (`Workflow/Model/ModelImportWorkflow.h`, `ModelImportOptions.h`)：7 阶段原生模型导入（含 `$includemodel` 动画、CS2 官方 86 骨重定向、FBX 7.4、内嵌 `MaterialConvertWorkflow` 关联材质、`modeldoc41` `.vmdl`、批量编译与回滚）。
* `ParticleImportWorkflow` (`Workflow/Particle/ParticleImportWorkflow.h`, `ParticleImportOptions.h`)：全原生 C++20 流水线（支持本地 `sourcePcfPaths` 与 BSP 相对 `pcfRelativePaths`、跨 PCF 闭包、CS2 纹理复用 + `VtexAssetExporter`、自定义模型委托 `ModelImportWorkflow`、`vpcf66` 写出与单批编译）。
* `SoundscapeConvertWorkflow` (`Workflow/Soundscape/SoundscapeConvertWorkflow.h`, `SoundscapeConvertOptions.h`)：`convertContent`、`convertFile`、`execute`。

---

## 2. Application 层 (`cs2importer_application`, `src/Application/`)

CMake 以 `PRIVATE` 链接 `Workflow` 与 `Domain`，公共头文件通过前置声明隔离底层类型。

### 2.1 `Application::Async`
* `AsyncTaskRunner` (`Application/Async/AsyncTaskRunner.h`)：三平面调度器——`runTask<T>`、`runChildTask<T>`、`runBackground`、`runWorkflowTask<T>`（独立日志目录）、`runSystemTask<T>`（`SystemTaskLog`，`taskId=0`）；内置顶层异常屏障与终态仲裁。
* `AsyncTaskSlot` (`Application/Async/AsyncTaskSlot.h`)：单飞并发槽，为 PassKey + `enable_shared_from_this` QObject 服务统一封装 `weak_from_this().lock()`、原子互斥、`Qt::QueuedConnection` 信号、`qScopeGuard` 回滚与线程安全 `TaskHandle` 取消。
* `SystemTaskLog` / `TaskHandle` (`SystemTaskLog.h`, `TaskHandle.h`)。

### 2.2 `Application::Common`
* `BaseImportRequest` & `ValidatedBaseImport` (`Application/Common/BaseImportDTOs.h`)。
* `ImportPrerequisiteService` (`Application/Common/ImportPrerequisiteService.h`)：`prepare(request[, context[, requireSource1]])`——校验路径/Addon、获取共享 `vpk.signatures` 排他租约并确保 `vpkIndex`/`cs2Index` 就绪。
* `Internal::ImportServiceHelpers` (`Application/Common/Internal/ImportServiceHelpers.h`)：`cleanRelativeList`、`cleanLocalPathList`、`collectMapsSearchDirs`、`resolveSearchTargets`、`runMapBatchScan<ResultDtoT>`（多地图批量扫描通用模板）。

### 2.3 `Application::Environment`, `Package`, `Logging`
* `GameEnvironmentService` (`Environment/GameEnvironmentService.h`)：静态 `cleanPath(pathOrUrl)`、`expandSourcePaths(rawPaths, allowedExtensions)`；环境探测/校验/Addon 列举（异步走 `runSystemTask`）；持有共享 `VpkSignatureLeaseService`。
* `SteamService` / `GameDetectService` / `VpkSignatureLeaseService` / `GameInstallationInfo` (`Environment/`)。
* `VpkIndexService` (`Package/VpkIndexService.h`)：PassKey + `create()` 管理，按游戏分类单包 SHA-256 持久化 `<AppDir>/data/indices/<category>/<sha256>.vpkidx`，进程内快路径 + 单飞去重；后台构建走 `runSystemTask`。
* `TaskLogService` & `TaskLogDTOs` (`Logging/TaskLogService.h`, `TaskLogDTOs.h`)：**UI 消费日志唯一通道**；私有 `SinkBridge` 双阶段 `detach()` 防 UAF，33ms 帧合批发射 `taskUpdatesReceived`。

### 2.4 业务门面服务（PassKey + `create()` + `AsyncTaskSlot`）
* `MaterialConvertService` (`Application/Material/MaterialConvertService.h`, `MaterialConvertDTOs.h`)：`convertMaterialsAsync`、`scanMapMaterialsAsync`、`scanMaterialSourcesAsync`（预过滤 legacy VMAT）及对应 `cancelCurrent*` / `is*` / `*Changed`。
* `ModelImportService` (`Application/Model/ModelImportService.h`, `ModelImportDTOs.h`)：`importModelsAsync`、`scanMapModelsAsync` 及对应取消与状态信号。
* `ParticleImportService` (`Application/Particle/ParticleImportService.h`, `ParticleImportDTOs.h`)：`importParticlesAsync`、`scanMapParticlesAsync`（仅 BSP）及对应取消与状态信号，支持 `setWorkflowRunner` 注入。
* `SoundscapeConvertService` (`Application/Soundscape/SoundscapeConvertService.h`)：无状态静态门面，返回 `TaskHandle`。

---

## 3. UI 与 QML (`cs2importer_ui`, `src/UI/`, `src/qml/`)

仅消费 Application 门面与 DTO，不链接/包含 `Domain`、`Workflow`、`Core::Logging` 或 `Core::FileSystem`。

* `UI::Controllers::MainController` (`UI/Controllers/MainController.h`)：
  * 属性：`activeTab`（0=Map, 1=Model, 2=Particle, 3=Material）、`theme`、`appVersion`、`isProcessing`、`isScanningMap`、`isScanningMaterials`、`isBusy`、`canStart`。
  * `Q_INVOKABLE`：`toNativePath(s)`、`expandSourcePaths`、`scanMap{Particles,Materials,Models}`、`scanMaterialSources`、`start{ParticleImport,MaterialConversion,ModelImport}`。
  * 槽与清理：`setActiveTab`、`cycleTheme`、`startImport`、`stopImport`、`toggleLogWindow`、`cancelAllOperations()`。
* `UI::ViewModels::GameViewModel` (`UI/ViewModels/GameViewModel.h`)：游戏检测、Addon 异步刷新、租约状态与后台 `VpkIndexService` 预热。
* `UI::ViewModels::LogViewModel` & `LogMessageListModel` (`UI/ViewModels/LogViewModel.h`)：订阅 `TaskLogService`，`toolTaskUpdated` 事件驱动 `ToolLogWindow`（零轮询），消息列表 `std::deque` 5000 行上限。
* **共享 QML 组件 (`src/qml/cs2importer/components/`)**：
  * `SourceFileListBox.qml`：属性 `files`/`bspSourceMap`/`allowedExtensions`/`allowFolders`/`allowMapImport`/`pathExpander`/`useAsyncPathScan`/`enabledState`；方法 `addFiles`/`addFolder`/`addMapEntries`/`activeExtraPackArchives`/`removeFileAt`/`clearAll`。
  * `OptionsGroupBox.qml`（带滚轮选项组）、`ImportActionBar.qml`（START/STOP 操作栏）、`GameSelectorBox.qml`、`StyledCheckBox.qml`、`LogTaskCard.qml`。
  * 标签与窗口：`Main.qml`、`tabs/{MapTab,ModelTab,ParticleTab,MaterialTab}.qml`、`LogWindow.qml`、`ToolLogWindow.qml`。
