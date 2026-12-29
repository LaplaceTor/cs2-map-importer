# Game、Asset、Package、BSP、Map 与 CS2 Tool API 字典 (`src/Domain/`)

> 返回总索引：[`../INDEX.md`](../INDEX.md)。本页覆盖 `Domain::Asset`、`Domain::Game`、`Domain::Package`、`Domain::Bsp`、`Domain::Map` 与 `Domain::Tool`。

---

## 1. `Domain::Asset`
* `AssetPath` (`Domain/Asset/AssetPath.h`)：Valve 相对路径值对象与规范化工具：
  * `normalizeAssetRelativePath(rawPath, requiredPrefix = {}, requiredExtension = {})`：统一 `/`、去前导 `/` 与 `//`、小写化、拦截越界，可选强制前缀（如 `u"materials/"`）与扩展名（如 `u".vmt"`），无效返回空串。
  * `normalizeRelativePath(rawPath, toLower = false)`、`replaceExtension(relativePath, newExtension)`、`sanitizeAssetName`、`fromFilesystemPath`、`toFilesystemPath`/`resolve`。
* `AssetLocateStrategy` (`Domain/Asset/AssetLocateStrategy.h`)：接收 `(relativeAssetPath, targets, PackArchivePool&, const VpkIndex* vpkIndex, const VpkIndex* cs2Index, CancellationToken)`，按 `CS2 Native → Loose File → 优先级感知 VPK` 执行零开包定位（仅对未入 `coversVpk` 的 VPK 回退探测），返回 `Core::Result<AssetLocateOutcome>`（`AssetMatchKind`: `NotFound`, `LooseFile`, `PackEntry`, `NativeCs2`）。
* `AssetLocation` / `AssetType` / `AssetTypeDetector` (`Domain/Asset/AssetLocation.h`, `AssetType.h`, `AssetTypeDetector.h`)。

## 2. `Domain::Game`
* `GameRegistry` (`Domain/Game/GameRegistry.h`)：`allDefinitions`、`findByType`、`findById`、`findByNameOrAlias`、`findByAppId`、`findAllByAppId`、`displayNamesForEngine(EngineType)`、`gameTypeToString`/`stringToGameType`。
* `SteamGameLocator` (`Domain/Game/SteamGameLocator.h`)：独占 Steam VDF/ACF 解析（`parseLibraryFolders`、`discoverLibraries`、`readAppInstallDir`、`readAppName`、`resolveGamesInLibrary`、`resolveGameInLibrary`）。
* `GameInstallationResolver` (`Domain/Game/GameInstallationResolver.h`)：`resolveSource1`、`resolveSource2`、`inspectGameInfo`、`resolveGameDirectory`、`listSource2Addons`（严格探测 `content/csgo_addons`）、`resolveIndexCategory(gameId, gameInfo*)`、`resolveCs2VpkTargets(cs2BasePath)`、`resolveSource1VpkTargets(gameId, gameInfoPathOrDir, outCacheCategory*)`。
* 其余类型：`GameType`、`EngineType`、`GameDefinition`、`GameErrors`、`SearchTarget`、`GameInfo`、`GameInfoParser`、`SearchPathResolver`、`GameValidator`。

## 3. `Domain::Package`
* `PackArchive` (`Domain/Package/PackArchive.h`)：原生 C++20 VPK v1/v2（含分卷 `_dir.vpk` / `preloadBytes`）与 BSP 嵌入包只读抽象；`open`、`listEntries`、`hasEntry`、`readEntry`、`extractEntryToFile(entryPath, destFile, token, expectedBaseDir)`（单次 `readEntry` + Tier 2 校验）、`extractAllToDirectory`。
* `PackArchivePool` (`Domain/Package/PackArchivePool.h`)：归档 LRU 池，键粒度 `OpeningEntry` 条件变量防并发重复开包。
* `BspPackExtractor` (`Domain/Package/BspPackExtractor.h`)：BSP Pakfile 并发提取器（受控局部 `QThreadPool` + `CancellationToken` + Tier 1/2 路径校验）。
* `VpkArchiveIndex` / `VpkIndex` / `VpkIndexBuilder` (`Domain/Package/VpkIndex.h`, `VpkIndexBuilder.h`)：单包 SHA-256 不可变 `.vpkidx` 快照（`CS2VPKA1` v1）与按优先级合并的只读索引（`compose`、`coversVpk`、O(1) `findVpkForEntry`、`hasEntry`、`hasCs2NativeAsset`）。
* **Domain 内部共享原语 (`Domain/Package/Internal/`)**（供 Domain 内各解析器直接复用）：
  * `BspHeader.h`：`readLittleEndianBspHeader(QIODevice&, sourceContext)`（兼容 Contagion v27 与 L4D2 v21 倒置 Lump 表）。
  * `ZlibHelper.h`：`inflateExact(compressed, expectedSize, windowBits, context)`（raw Deflate 用 `-MAX_WBITS`，zlib 包裹流用 `MAX_WBITS`）。
  * `Lzma1Decoder.h`：Valve `'LZMA'` Lump 与 ZIP Method 14 LZMA1 解码器。
  * `BspPakZipReader.h`：内存 BSP Pakfile ZIP 读取器。

## 4. `Domain::Bsp` & `Domain::Map`
* `BspDecompiler` & `BspDecompileConfig` (`Domain/Bsp/BspDecompiler.h`, `BspDecompileConfig.h`)：原生 C++20 进程内 Source 1 `.bsp → .vmf` 反编译器（替代 `bspsrc`）；提供 `decompile(bspPath, outputVmfPath, config, expectedBaseDir)` 与 `decompileToBuffer(...)`。
* `MapAssetScanner` (`Domain/Map/MapAssetScanner.h`)：纯 Domain 地图资产扫描器（遵循 `CVMFtoVMAP` 规则，递归扫描 `func_instance` 并防深度/循环溢出）：
  * `scanMaterials` / `scanVmfMaterials` / `scanBspMaterials` → `MapMaterialScanResult`（`materialRelativePaths`, `skyboxNames`, `warnings`, `isBsp`, `instancesScanned`）。
  * `scanModels` / `scanVmfModels` / `scanBspModels` → `MapModelScanResult`（静态模型 `sprp` + 实体 `.mdl`）。
  * `scanBspParticles` → `MapParticleScanResult`（解析 BSP PakFile 与同级 `maps/<map>_particles.txt` 清单及内嵌 `.pcf`）。

## 5. `Domain::Tool`
* `Cs2PathLayout` (`Domain/Tool/Cs2PathLayout.h`)：集中解析 CS2 路径（`resourceCompilerExecutable`、`resourceInfoExecutable`、`source1ImportExecutable`、`gameDirectory`、`gameInfoFile`、`vpkSignaturesFile`、`contentAddonsDirectory`、`gameAddonsDirectory`、`addonContentDirectory`、`addonGameDirectory`）。
* `ResourceCompilerTool` & `ResourceCompilerLogParser` (`Domain/Tool/ResourceCompilerTool.h`, `ResourceCompilerLogParser.h`)：`resourcecompiler.exe` 封装（>1 文件自适应 `TempFile` 生成 `-filelist`，`compiledAssetPaths` 通用编译产物收集，通过 `taskCtx->createToolSubTask` 绑定日志）。
* `ResourceInfoTool` (`Domain/Tool/ResourceInfoTool.h`)：`resourceinfo.exe` 封装（`extractBlock(ResourceInfoOptions, taskCtx*)`，用于读取 `.vmdl_c` 等编译资源块）。
* `Source1ImportTool` & `Source1ImportLogParser` (`Domain/Tool/Source1ImportTool.h`)：保留的 `source1import.exe` 封装（新导入流程一律走原生 C++20，不再调用）。
* `ToolErrors` (`Domain/Tool/ToolErrors.h`)：`ToolErrorCode`, `ToolErrors::is`。
