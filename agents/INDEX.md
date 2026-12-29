# CS2 Map Importer — Agent 文档与能力总索引

编写新功能、解析器、写入器、流水线、异步服务或 QML 组件前，先在本页按需求定位已有轮子与精确头文件（**Reuse-First**），避免重复造轮子。架构分层与单点防御规则见 [`ARCHITECTURE.md`](../ARCHITECTURE.md)。

---

## 1. 文档导航

| 文档 | 适用场景 |
| :--- | :--- |
| [`api/recipes.md`](api/recipes.md) | **直接套用代码范式**：二进制读取、KV3 写盘、`Result` 透传、路径规范化、多源资产读、回滚+编译、VTEX 导出、`AsyncTaskSlot`、QML 共享组件 |
| [`api/core.md`](api/core.md) | `Core` 基础设施全量接口（Binary、KV1/KV3、Result、Path、FileSystem、Hash、Temp、Process、Logging） |
| [`api/game-package-map.md`](api/game-package-map.md) | 游戏检测/VPK 索引、`AssetPath`、`PackArchive`/`BspPackExtractor`、`BspDecompiler`、`MapAssetScanner`、CS2 工具封装（`Cs2PathLayout`/`ResourceCompilerTool`/`ResourceInfoTool`） |
| [`api/material.md`](api/material.md) | 材质与纹理全链路：`VmtParser`（含 Patch 与 legacy VMAT）、`MaterialTranslator`、`MaterialProxyCompiler`、`MaterialTextureSynthesizer`、`VtexBuilder`、`VtfCodec`、`TgaCodec`、`TextureIO`、`ColorSpace`、`SkyboxCubeBuilder`、`TextureProcess` |
| [`api/model.md`](api/model.md) | 模型原生全链路：`Source1ModelParser`、`Cs2CharacterSkeletonLoader`、`CharacterRigRetargeter`、`ModelFbxWriter`、`ModelVmdlWriter`、`ModelMath` |
| [`api/particle-audio.md`](api/particle-audio.md) | 粒子原生全链路（`DmxBinaryReader`、`PcfParser`、`ParticleOperatorCatalog`、`ParticleTranslator`、`VpcfKv3Writer`）与音景（`Soundscape*`、`SoundEventKv3Writer`） |
| [`api/workflow-app-ui.md`](api/workflow-app-ui.md) | `Workflow::Common` 共享基座、4 大导入流水线、`Application` 并发与服务门面、`MainController`/ViewModels 与 QML 共享组件 |
| [`async/async-error-handling.md`](async/async-error-handling.md) | 三平面任务、`AsyncTaskSlot`、三层诊断、`ExecutionGuard` 单点屏障、终态冲突仲裁矩阵、`createToolSubTask` 绑定 |
| [`review/architecture-review.md`](review/architecture-review.md) | 模块落地状态表、演进路线图、Reuse-First / Deep Module 审查清单与红线异味 |

---

## 2. 按需求速查已有接口 (Intent → Existing API)

### 2.1 Core 基础原语（详参 [`api/core.md`](api/core.md)）

| 你想做什么 | 直接使用的 API | 精确头文件 |
| :--- | :--- | :--- |
| 读小端/大端二进制、POD、C 串、float16、游标解析 | `BinarySpanReader`, `readPod`, `readU16LE`/`U32LE`/`F32LE`, `decodeFloat16`, `asByteSpan` | `Core/Binary/BinaryReader.h` |
| 流式/DOM 解析或写出 KV1 / VDF / VMF / VMT | `KeyValuesLexer`, `KeyValuesReader`, `KeyValuesWriter`, `KeyValuesDocument` | `Core/KeyValues/KeyValuesReader.h`, `Core/KeyValues/KeyValuesWriter.h` |
| 构造、格式化与原子写入 KV3 文本 | `Kv3Object`, `Kv3Array`, `Kv3Value`, `Kv3Writer::writeToString` / `writeToFile` | `Core/KeyValues/Kv3Document.h`, `Core/KeyValues/Kv3Writer.h` |
| 跨类型透传非成功 `Result<T>` 或映射值 | `res.propagateNonSuccess<U>()`, `res.map(fn)` | `Core/Result/Result.h` |
| 组合安全子路径 / 内核句柄防路径逃逸校验 | `FilesystemPath::resolveBelow`, `FilesystemPath::verifyFileWithinBase` | `Core/Path/FilesystemPath.h` |
| 规范化目录根 / 清洗文件名或标识符 | `PathUtils::normalizeSearchRoot`, `sanitizeFilename`, `sanitizeIdentifier` | `Core/Path/PathUtils.h` |
| 递归按扩展名收集文件 / 原子落盘 / 排他租约 | `FileSystem::collectFilesByExtension`, `AtomicFile`, `FileLease` | `Core/FileSystem/FileSystem.h`, `Core/FileSystem/AtomicFile.h` |
| 计算文件或内存 SHA-256 | `Core::Hash::Sha256::compute` | `Core/Hash/Sha256.h` |
| RAII 临时文件/目录（支持 `-filelist`） | `TempFile`, `TempDirectory` | `Core/Temp/TempFile.h`, `Core/Temp/TempDirectory.h` |
| 流式运行外部 CLI 进程 | `ProcessRunner::run`, `ProcessOptions`, `ProcessResult` | `Core/Process/ProcessRunner.h` |
| 任务日志与派生隐藏工具子任务 | `LogManager`, `TaskLoggingContext::createToolSubTask` | `Core/Logging/LogManager.h`, `Core/Logging/TaskLoggingContext.h` |

### 2.2 资产路径、归档、地图、游戏与 CS2 工具（详参 [`api/game-package-map.md`](api/game-package-map.md)）

| 你想做什么 | 直接使用的 API | 精确头文件 |
| :--- | :--- | :--- |
| 规范化 Valve 相对路径（强制前缀/扩展名）或换后缀 | `AssetPath::normalizeAssetRelativePath`, `normalizeRelativePath`, `replaceExtension` | `Domain/Asset/AssetPath.h` |
| 扫描 VMF / BSP 引用的材质、天空盒、模型、BSP 粒子 | `MapAssetScanner::scanMaterials` / `scanModels` / `scanBspParticles` | `Domain/Map/MapAssetScanner.h` |
| 进程内反编译 Source 1 `.bsp → .vmf` | `Domain::Bsp::BspDecompiler`, `Workflow::Common::BspDecompileWorkflow` | `Domain/Bsp/BspDecompiler.h`, `Workflow/Common/BspDecompileWorkflow.h` |
| 读取 VPK / BSP 嵌入包、LRU 归档池、O(1) 索引与并发提取 | `PackArchive`, `PackArchivePool`, `VpkIndex`, `BspPackExtractor` | `Domain/Package/PackArchive.h`, `Domain/Package/PackArchivePool.h`, `Domain/Package/VpkIndex.h`, `Domain/Package/BspPackExtractor.h` |
| Domain 内部解析 VBSP 头 / Deflate / LZMA1 解压 | `readLittleEndianBspHeader`, `inflateExact`, `Lzma1Decoder` | `Domain/Package/Internal/BspHeader.h`, `Domain/Package/Internal/ZlibHelper.h`, `Domain/Package/Internal/Lzma1Decoder.h` |
| 解析游戏定义、Steam 库、`gameinfo`、Addon 与 VPK 目标 | `GameRegistry`, `SteamGameLocator`, `GameInstallationResolver` | `Domain/Game/GameRegistry.h`, `Domain/Game/SteamGameLocator.h`, `Domain/Game/GameInstallationResolver.h` |
| 获取 CS2 目录/工具路径、调用 `resourcecompiler` / `resourceinfo` | `Cs2PathLayout`, `ResourceCompilerTool`, `ResourceInfoTool` | `Domain/Tool/Cs2PathLayout.h`, `Domain/Tool/ResourceCompilerTool.h`, `Domain/Tool/ResourceInfoTool.h` |

### 2.3 材质、模型、粒子、音景原生引擎

| 你想做什么 | 直接使用的 API | 精确头文件 | 详参 |
| :--- | :--- | :--- | :--- |
| 解析 VMT（含递归 Patch 展平）或检测/解析 legacy VMAT | `VmtParser::parse`, `inspectLegacyVmat`, `parseLegacyVmat` | `Domain/Material/VmtParser.h` | [`api/material.md`](api/material.md) |
| VMT→VMAT 规划与生成、Proxies 编译、PBR 像素合成、VTEX/MKS | `MaterialTranslator`, `MaterialProxyCompiler`, `MaterialTextureSynthesizer`, `VtexBuilder` | `Domain/Material/MaterialTranslator.h`, `Domain/Material/MaterialProxyCompiler.h`, `Domain/Material/MaterialTextureSynthesizer.h`, `Domain/Material/VtexBuilder.h` | [`api/material.md`](api/material.md) |
| 解码 VTF/TGA、读写纹理、sRGB 色彩空间、3D 天空盒 4x3 | `VtfCodec`, `TgaCodec`, `TextureIO`, `ColorSpace`, `SkyboxCubeBuilder` | `Domain/Material/VtfCodec.h`, `Domain/Material/TgaCodec.h`, `Domain/Material/TextureIO.h`, `Domain/Material/ColorSpace.h`, `Domain/Material/SkyboxCubeBuilder.h` | [`api/material.md`](api/material.md) |
| 解析 `.mdl/.vvd/.vtx/.phy/.ani`、加载 CS2 86 骨骨架、角色重定向 | `Source1ModelParser`, `Cs2CharacterSkeletonLoader`, `CharacterRigRetargeter` | `Domain/Model/Source1ModelParser.h`, `Domain/Model/Cs2CharacterSkeletonLoader.h`, `Domain/Model/CharacterRigRetargeter.h` | [`api/model.md`](api/model.md) |
| 写 Binary FBX 7.4、生成 `modeldoc41` `.vmdl`、骨架数学 | `ModelFbxWriter`, `ModelVmdlWriter`, `Internal::ModelMath` | `Domain/Model/ModelFbxWriter.h`, `Domain/Model/ModelVmdlWriter.h`, `Domain/Model/Internal/ModelMath.h` | [`api/model.md`](api/model.md) |
| 解析 DMX/PCF 并原生转换为 CS2 `vpcf66`（bv=12） | `DmxBinaryReader`, `PcfParser`, `ParticleOperatorCatalog`, `ParticleTranslator`, `VpcfKv3Writer` | `Domain/Particle/DmxBinaryReader.h`, `Domain/Particle/PcfParser.h`, `Domain/Particle/ParticleTranslator.h`, `Domain/Particle/VpcfKv3Writer.h` | [`api/particle-audio.md`](api/particle-audio.md) |
| 解析 Source 1 Soundscape 并写出 `.vsndevts` | `SoundscapeParser`, `SoundscapeToSoundEventConverter`, `SoundEventKv3Writer` | `Domain/Audio/SoundscapeParser.h`, `Domain/Audio/SoundscapeToSoundEventConverter.h`, `Domain/Audio/SoundEventKv3Writer.h` | [`api/particle-audio.md`](api/particle-audio.md) |

### 2.4 Workflow 共享基座、Application 服务与 UI/QML（详参 [`api/workflow-app-ui.md`](api/workflow-app-ui.md)）

| 你想做什么 | 直接使用的 API | 精确路径 |
| :--- | :--- | :--- |
| 统一工作流取消、日志与步骤进度 | `Workflow::Common::ImportContext` | `Workflow/Common/ImportContext.h` |
| 工作流多源内存读取（覆盖/同级/本地根/BSP/VPK/CS2 原生去重） | `Workflow::Common::MultiSourceAssetReader` | `Workflow/Common/MultiSourceAssetReader.h` |
| 追踪新建产物并在失败/取消时跨 content/game 双目录逆序回滚 | `Workflow::Common::ArtifactRollbackTracker` | `Workflow/Common/ArtifactRollbackTracker.h` |
| 工作流批量调用 `resourcecompiler.exe` | `Workflow::Common::ResourceCompileHelper::compileBatch` | `Workflow/Common/ResourceCompileHelper.h` |
| 将 VTF 字节流导出为 PNG（+ MKS）+ `.vtex` | `Workflow::Common::VtexAssetExporter::exportFromVtfBytes` | `Workflow/Common/VtexAssetExporter.h` |
| 资产落盘提取（支持伴随文件）与定位 | `Workflow::Common::AssetLocator`, `AssetExtractor` | `Workflow/Common/AssetLocator.h`, `Workflow/Common/AssetExtractor.h` |
| 复用完整导入/转换流水线 | `MaterialConvertWorkflow`, `ModelImportWorkflow`, `ParticleImportWorkflow`, `SoundscapeConvertWorkflow` | `Workflow/Material/MaterialConvertWorkflow.h`, `Workflow/Model/ModelImportWorkflow.h`, `Workflow/Particle/ParticleImportWorkflow.h`, `Workflow/Soundscape/SoundscapeConvertWorkflow.h` |
| 三平面异步调度 / 单飞异步 QObject 并发槽 | `AsyncTaskRunner`, `AsyncTaskSlot` | `Application/Async/AsyncTaskRunner.h`, `Application/Async/AsyncTaskSlot.h` |
| 校验导入前置（路径/租约/VPK 索引）/ 多地图扫描辅助 | `ImportPrerequisiteService`, `Internal::ImportServiceHelpers` | `Application/Common/ImportPrerequisiteService.h`, `Application/Common/Internal/ImportServiceHelpers.h` |
| URL 清洗、扩展名展开、日志唯一通道 | `GameEnvironmentService::cleanPath`/`expandSourcePaths`, `TaskLogService` | `Application/Environment/GameEnvironmentService.h`, `Application/Logging/TaskLogService.h` |
| UI 统一忙态与原生路径转换 / 共享 QML 组件 | `MainController`, `SourceFileListBox`, `OptionsGroupBox`, `ImportActionBar` | `UI/Controllers/MainController.h`, `src/qml/cs2importer/components/` |
