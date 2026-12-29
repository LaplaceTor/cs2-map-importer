# 高频共享设施标准用法 (How-To Recipes)

> 返回总索引：[`../INDEX.md`](../INDEX.md)。本页收集最容易被重复实现的 9 类跨层设施标准调用范式，直接按模板复用。

---

## 1. 二进制读取 (`Core/Binary/BinaryReader.h`)
```cpp
auto span = Core::Binary::asByteSpan(rawBytes);
Core::Binary::BinarySpanReader reader(span);
const std::uint32_t magic = reader.readUInt32();
MyHeader header{};
if (!reader.readPod(header) || reader.hasError()) {
    return Core::Result<MyAsset>::failure(
        Core::Error::ErrorCode::InvalidFile,
        QCoreApplication::translate("MyParser", "Truncated binary header"),
        reader.errorMessage());
}
```

## 2. KV3 构造与原子写盘 (`Core/KeyValues/Kv3Document.h`, `Kv3Writer.h`)
```cpp
Core::KeyValues::Kv3Object root;
root.set(QStringLiteral("_class"), QStringLiteral("CParticleSystemDefinition"));
root.set(QStringLiteral("m_vecOrigin"), Core::KeyValues::Kv3Array::fromVec3(0.0, 0.0, 16.0));
root.set(QStringLiteral("m_hTexture"), Core::KeyValues::Kv3Value::resource(QStringLiteral("materials/foo.vtex")));

// 自动执行字符串转义、AtomicFile 原子落盘与 expectedBaseDir Tier 2 内核句柄校验
return Core::KeyValues::Kv3Writer::writeToFile(
    root, Core::KeyValues::Kv3Writer::kGenericHeader, destPath, expectedBaseDir);
```

## 3. `Result<T>` 非成功透传与值映射 (`Core/Result/Result.h`)
```cpp
auto parseRes = Domain::Material::VmtParser::parse(bytes, relPath);
if (!parseRes.isSuccess()) {
    return parseRes.propagateNonSuccess<MyOutput>(); // 自动保真透传 Cancelled / Skipped / Failure
}
// 映射成功值（同时保留 partialValue）
return workflowRes.map([](const Workflow::Model::ModelImportResult& r) { return toDto(r); });
```

## 4. Valve 相对路径规范化 (`Domain/Asset/AssetPath.h`)
```cpp
// 强制前缀 "materials/" 与扩展名 ".vmt"，自动统一 '/'、小写化并拒绝越界路径（无效返回空串）
const QString vmtRel = Domain::Asset::AssetPath::normalizeAssetRelativePath(
    rawPath, u"materials/", u".vmt");
const QString vmatRel = Domain::Asset::AssetPath::replaceExtension(vmtRel, u".vmat");
```

## 5. 工作流多源内存读取 (`Workflow/Common/MultiSourceAssetReader.h`)
```cpp
Domain::Package::PackArchivePool localPool;
auto& pool = options.archivePool ? *options.archivePool : localPool;

Workflow::Common::MultiSourceAssetReaderConfig readerCfg;
readerCfg.directAssetOverrides = &options.directAssetOverrides;
readerCfg.localSearchRoots = &options.localSearchRoots;
readerCfg.extraPackArchives = &options.extraPackArchives;
readerCfg.searchTargets = &options.searchTargets;
readerCfg.vpkIndex = options.vpkIndex.get();
readerCfg.cs2Index = options.cs2Index.get();
readerCfg.overwriteNativeAssets = options.overwriteNativeAssets;
readerCfg.warningCallback = [&](const QString& w) { context.warning(w); };

Workflow::Common::MultiSourceAssetReader reader(readerCfg, pool, context.token());
auto loaded = reader.locateAndRead(relPath, /*checkCs2Native=*/true);
if (!loaded.isSuccess()) return loaded.propagateNonSuccess<MyResult>();
if (loaded->kind == Domain::Asset::AssetMatchKind::NativeCs2) { /* 跳过 CS2 原生资产 */ }
```

## 6. 工作流双目录回滚与批量编译 (`ArtifactRollbackTracker.h`, `ResourceCompileHelper.h`)
```cpp
const auto gameAddonDir = Domain::Tool::Cs2PathLayout::addonGameDirectory(options.cs2BaseDir, addonName);
Workflow::Common::ArtifactRollbackTracker rollback(options.destContentDir, gameAddonDir);

// 仅记录新建文件（回滚只删新建）和待编译输入
if (!fileExistedBefore) rollback.recordCreatedFile(outPath.toQString());
rollback.addCompilableFile(outPath.toQString());

// 批量调用 resourcecompiler.exe
Workflow::Common::ResourceCompileRequest compileReq;
compileReq.cs2BaseDir = options.cs2BaseDir;
compileReq.inputFiles = rollback.compilableFiles();
compileReq.stepDescription = QCoreApplication::translate("MyWorkflow", "Compiling resources...");
compileReq.stepTargetProgress = 0.95;
auto compileRes = Workflow::Common::ResourceCompileHelper::compileBatch(compileReq, context);
if (!compileRes.isSuccess()) {
    if (options.cleanupOnFailure) rollback.rollback(context);
    return compileRes.propagateNonSuccess<MyResult>();
}
```

## 7. VTF → PNG / MKS / `.vtex` 导出 (`Workflow/Common/VtexAssetExporter.h`)
```cpp
Workflow::Common::VtexExportRequest req{
    .vtfBytes = vtfBytes,
    .sourceVtfLabel = vtfRelPath,
    .targetVtexRelPath = targetVtexRelPath,
    .destContentDir = options.destContentDir,
    .isNormalMap = isNormal,
    .subrectCrop = optionalCropRect,
};
auto exportRes = Workflow::Common::VtexAssetExporter::exportFromVtfBytes(req, context.token());
```

## 8. 单飞异步 Application Service 与多地图扫描 (`AsyncTaskSlot.h`, `ImportServiceHelpers.h`)
```cpp
// 在 PassKey + std::enable_shared_from_this<MyService> 的 QObject 服务中：
return m_importSlot.launch<MyResultDTO>(
    this,
    tr("Service must be managed by std::shared_ptr"),
    tr("An operation is already in progress"),
    tr("Failed to start operation"),
    [](MyService& svc, bool active) { emit svc.isImportingChanged(active); },
    [request](const std::shared_ptr<MyService>& self, auto onDone) {
        return Async::AsyncTaskRunner::runWorkflowTask<MyResultDTO>(
            QStringLiteral("My Import"), assetName, self.get(),
            [self, request](auto taskCtx, auto token) { /* 调 ImportPrerequisiteService & Workflow */ },
            std::move(onDone));
    },
    std::move(callback));
```
多地图批量扫描统一复用 `Application::Common::Internal::runMapBatchScan<ResultDtoT>(...)`（自动处理取消、单图失败降级为 warning、BSP `extraPackArchives` 去重与零成功兜底失败）。

## 9. QML 新 Tab 复用共享组件 (`src/qml/cs2importer/components/`)
* 文件输入与 BSP 来源追踪：`SourceFileListBox`（配置 `allowedExtensions`、`allowFolders: true`、`allowMapImport: true`、`pathExpander: mainControllerInstance`；地图扫描完成后调 `addMapEntries(entries, extraPackArchives)`，开始导入时传 `activeExtraPackArchives()`）。
* 选项面板与操作按钮：`OptionsGroupBox { StyledCheckBox { ... } }` + `ImportActionBar { startEnabled: ...; stopEnabled: ... }`。
