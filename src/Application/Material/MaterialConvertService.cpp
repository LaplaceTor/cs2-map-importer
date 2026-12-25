#include "Application/Material/MaterialConvertService.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QMetaObject>
#include <QScopeGuard>
#include <QSet>
#include <QThreadPool>

#include "Application/Async/AsyncTaskRunner.h"
#include "Application/Common/ImportPrerequisiteService.h"
#include "Application/Common/Internal/ImportServiceHelpers.h"
#include "Application/Environment/GameEnvironmentService.h"
#include "Application/Package/VpkIndexService.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/FileSystem.h"
#include "Core/Logging/TaskLoggingContext.h"
#include "Core/Path/PathUtils.h"
#include "Domain/Asset/AssetPath.h"
#include "Domain/Game/GameInstallationResolver.h"
#include "Domain/Map/MapAssetScanner.h"
#include "Domain/Material/VmtParser.h"
#include "Workflow/Common/ImportContext.h"
#include "Workflow/Material/MaterialConvertOptions.h"
#include "Workflow/Material/MaterialConvertWorkflow.h"

namespace Application::Material {

namespace {

using Common::Internal::cleanLocalPathList;
using Common::Internal::cleanRelativeList;
using Common::Internal::collectMapsSearchDirs;
using Common::Internal::resolveSearchTargets;
using Common::Internal::runMapBatchScan;

MaterialConvertRequest sanitizeRequest(const MaterialConvertRequest& request)
{
    MaterialConvertRequest cleaned = request;
    cleaned.source1GameDir = Environment::GameEnvironmentService::cleanPath(request.source1GameDir);
    cleaned.cs2BaseDir = Environment::GameEnvironmentService::cleanPath(request.cs2BaseDir);
    cleaned.s1GameInfoDir = Environment::GameEnvironmentService::cleanPath(request.s1GameInfoDir);
    cleaned.addonName = request.addonName.trimmed();
    cleaned.gameId = request.gameId.trimmed();
    cleaned.sourceMaterialPaths = cleanLocalPathList(request.sourceMaterialPaths);
    cleaned.materialRelativePaths = cleanRelativeList(request.materialRelativePaths);
    cleaned.explicitSpriteVmtPaths = cleanRelativeList(request.explicitSpriteVmtPaths);
    cleaned.skyboxNames = cleanRelativeList(request.skyboxNames);
    cleaned.extraPackArchives = cleanLocalPathList(request.extraPackArchives);
    return cleaned;
}

QString normalizeSearchRoot(const QString& root)
{
    return Core::Path::PathUtils::normalizeSearchRoot(root);
}

bool isSkyboxVmatPath(const QString& absPath)
{
    QString slashPath = absPath;
    slashPath.replace(u'\\', u'/');
    const QString lower = slashPath.toLower();
    return lower.contains(QStringLiteral("/materials/skybox/"))
        || lower.startsWith(QStringLiteral("materials/skybox/"));
}

bool isEligibleLegacyVmatFile(const QString& absPath)
{
    if (isSkyboxVmatPath(absPath)) {
        return false;
    }

    Core::Error::ExecutionContext readCtx{
        .stage = QStringLiteral("Inspecting VMAT for legacy_import"),
        .resourcePath = absPath
    };
    auto bytesRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<QByteArray> {
        return Core::Result<QByteArray>::success(Core::FileSystem::FileSystem::readAll(absPath));
    }, readCtx);
    if (!bytesRes.isSuccess()) {
        return false;
    }

    const Domain::Material::VmatLegacyInspectResult inspect =
        Domain::Material::VmtParser::inspectLegacyVmat(bytesRes.value());
    if (!inspect.hasLegacyImport) {
        return false;
    }

    const QString& shader = inspect.normalizedShaderName;
    if (shader == QLatin1String("sky")
        || shader == QLatin1String("sprite")
        || shader == QLatin1String("spritecard")) {
        return false;
    }
    return true;
}

QString normalizeMaterialStem(const QString& relPath)
{
    const QString stripped = Domain::Asset::AssetPath::replaceExtension(relPath, {});
    return Domain::Asset::AssetPath::normalizeAssetRelativePath(stripped, u"materials/", {});
}

bool requestRequiresSource1(const MaterialConvertRequest& request)
{
    if (!request.materialRelativePaths.isEmpty()
        || !request.explicitSpriteVmtPaths.isEmpty()
        || !request.skyboxNames.isEmpty()
        || !request.extraPackArchives.isEmpty()) {
        return true;
    }

    const QStringList discovered = Core::FileSystem::FileSystem::collectFilesByExtension(
        request.sourceMaterialPaths, {QStringLiteral(".vmt"), QStringLiteral(".vmat")});
    bool sawAnyVmat = false;
    for (const QString& f : discovered) {
        if (f.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)) {
            return true;
        }
        if (f.endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
            sawAnyVmat = true;
        }
    }
    for (const QString& rawPath : request.sourceMaterialPaths) {
        const QFileInfo fi(rawPath);
        if (fi.exists() && fi.isFile() && !fi.fileName().endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
            return true;
        }
    }

    return !sawAnyVmat;
}

void resolveLocalMaterialInputs(
    const QStringList& sourceMaterialPaths,
    Workflow::Material::MaterialConvertOptions& options,
    const Workflow::Common::ImportContext& context)
{
    if (sourceMaterialPaths.isEmpty()) {
        return;
    }

    QStringList expandedVmtFiles;
    QStringList expandedVmatFiles;
    QSet<QString> seenFiles;
    auto pushFile = [&](const QString& filePath) {
        const QString cleaned = QDir::cleanPath(filePath);
        const QString lower = cleaned.toLower();
        if (seenFiles.contains(lower)) {
            return;
        }
        if (lower.endsWith(QStringLiteral(".vmt"))) {
            seenFiles.insert(lower);
            expandedVmtFiles.append(cleaned);
        } else if (lower.endsWith(QStringLiteral(".vmat"))) {
            seenFiles.insert(lower);
            expandedVmatFiles.append(cleaned);
        }
    };

    for (const QString& rawPath : sourceMaterialPaths) {
        const QFileInfo fi(rawPath);
        if (!fi.exists()) {
            context.warning(MaterialConvertService::tr("Source material path does not exist: %1").arg(rawPath));
            continue;
        }
        if (fi.isFile()
            && !fi.fileName().endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)
            && !fi.fileName().endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
            context.warning(MaterialConvertService::tr("Ignoring unsupported source file: %1").arg(rawPath));
            continue;
        }
    }
    const QStringList collected = Core::FileSystem::FileSystem::collectFilesByExtension(
        sourceMaterialPaths, {QStringLiteral(".vmt"), QStringLiteral(".vmat")}, context.token());
    for (const QString& f : collected) {
        pushFile(f);
    }

    QSet<QString> knownS1DirRoots;
    for (const auto& target : options.searchTargets) {
        if (target.isDirectory() && !target.path().isEmpty()) {
            knownS1DirRoots.insert(normalizeSearchRoot(target.path().toString()).toLower());
        }
    }

    QSet<QString> seenLocalRoots;
    for (const auto& existingRoot : options.localSearchRoots) {
        if (!existingRoot.isEmpty()) {
            seenLocalRoots.insert(normalizeSearchRoot(existingRoot.toString()).toLower());
        }
    }
    QSet<QString> seenVirtualRoots;
    for (const auto& existingVRoot : options.virtualMaterialRoots) {
        if (!existingVRoot.isEmpty()) {
            seenVirtualRoots.insert(normalizeSearchRoot(existingVRoot.toString()).toLower());
        }
    }
    QSet<QString> seenMaterialRelPaths;
    QSet<QString> seenVmtStems;
    for (const QString& existing : options.materialRelativePaths) {
        const QString trimmedLower = existing.trimmed().toLower();
        seenMaterialRelPaths.insert(trimmedLower);
        const QString stem = normalizeMaterialStem(trimmedLower);
        if (!stem.isEmpty()) {
            seenVmtStems.insert(stem);
        }
    }

    auto registerLocalRoot = [&](const QString& candidateRoot) {
        const QString normalizedRoot = normalizeSearchRoot(candidateRoot);
        const QString rootKey = normalizedRoot.toLower();
        if (normalizedRoot.isEmpty() || knownS1DirRoots.contains(rootKey) || seenLocalRoots.contains(rootKey)) {
            return;
        }
        seenLocalRoots.insert(rootKey);
        options.localSearchRoots.emplace_back(normalizedRoot);
        context.info(
            MaterialConvertService::tr("Using local virtual Source 1 root: %1").arg(normalizedRoot));
    };

    // Pass 1: resolve all .vmt inputs first so source VMT always wins over .vmat at the same relative path.
    for (const QString& absPath : expandedVmtFiles) {
        QString slashPath = absPath;
        slashPath.replace(u'\\', u'/');
        const QStringList parts = slashPath.split(u'/', Qt::KeepEmptyParts);

        QVector<int> materialsIndices;
        for (int i = 1; i <= parts.size() - 2; ++i) {
            if (parts.at(i).compare(QStringLiteral("materials"), Qt::CaseInsensitive) == 0) {
                materialsIndices.append(i);
            }
        }

        if (!materialsIndices.isEmpty()) {
            int primaryIdx = materialsIndices.last();
            for (const int idx : materialsIndices) {
                const QString candidateKey = normalizeSearchRoot(parts.mid(0, idx).join(u'/')).toLower();
                if (knownS1DirRoots.contains(candidateKey)) {
                    primaryIdx = idx;
                    break;
                }
            }

            registerLocalRoot(parts.mid(0, primaryIdx).join(u'/'));
            for (int k = materialsIndices.size() - 1; k >= 0; --k) {
                const int idx = materialsIndices.at(k);
                if (idx != primaryIdx) {
                    registerLocalRoot(parts.mid(0, idx).join(u'/'));
                }
            }

            const QString relPath = parts.mid(primaryIdx).join(u'/').toLower();
            if (!options.directAssetOverrides.contains(relPath)) {
                options.directAssetOverrides.insert(relPath, Core::Path::FilesystemPath(absPath));
            }
            if (!seenMaterialRelPaths.contains(relPath)) {
                seenMaterialRelPaths.insert(relPath);
                options.materialRelativePaths.append(relPath);
            }
            seenVmtStems.insert(normalizeMaterialStem(relPath));
        } else {
            // Fallback for loose VMTs located outside any "materials/" directory hierarchy.
            const QFileInfo fi(absPath);
            const QString parentDir = normalizeSearchRoot(fi.absolutePath());
            const QString parentKey = parentDir.toLower();
            if (!parentDir.isEmpty() && !seenVirtualRoots.contains(parentKey)) {
                seenVirtualRoots.insert(parentKey);
                options.virtualMaterialRoots.emplace_back(parentDir);
            }

            const QString lowerName = fi.fileName().toLower();
            QString relPath = QStringLiteral("materials/%1").arg(lowerName);
            if (options.directAssetOverrides.contains(relPath)
                && options.directAssetOverrides.value(relPath).toString().compare(absPath, Qt::CaseInsensitive) != 0) {
                const QString folderTag = QFileInfo(parentDir).fileName().toLower();
                const QString basePrefix = folderTag.isEmpty()
                    ? QStringLiteral("materials")
                    : QStringLiteral("materials/%1").arg(folderTag);
                relPath = QStringLiteral("%1/%2").arg(basePrefix, lowerName);
                int suffix = 1;
                while (options.directAssetOverrides.contains(relPath)) {
                    relPath = QStringLiteral("%1/%2_%3.vmt")
                                  .arg(basePrefix, fi.completeBaseName().toLower())
                                  .arg(suffix++);
                }
            }

            options.directAssetOverrides.insert(relPath, Core::Path::FilesystemPath(absPath));
            if (!seenMaterialRelPaths.contains(relPath)) {
                seenMaterialRelPaths.insert(relPath);
                options.materialRelativePaths.append(relPath);
            }
            seenVmtStems.insert(normalizeMaterialStem(relPath));
            context.warning(
                MaterialConvertService::tr(
                    "VMT '%1' is outside a 'materials/' folder; mapping as '%2' and treating its directory as a virtual materials root")
                    .arg(absPath, relPath));
        }
    }

    // Pass 2: resolve legacy .vmat inputs, skipping any stem already provided by a source .vmt.
    QSet<QString> seenVmatRelPaths;
    const QString destContentKey = options.destContentDir.isEmpty()
        ? QString()
        : normalizeSearchRoot(options.destContentDir.toString()).toLower();

    for (const QString& absPath : expandedVmatFiles) {
        QString slashPath = absPath;
        slashPath.replace(u'\\', u'/');
        const QStringList parts = slashPath.split(u'/', Qt::KeepEmptyParts);

        QVector<int> materialsIndices;
        for (int i = 1; i <= parts.size() - 2; ++i) {
            if (parts.at(i).compare(QStringLiteral("materials"), Qt::CaseInsensitive) == 0) {
                materialsIndices.append(i);
            }
        }

        Workflow::Material::LegacyVmatInput vmatInput;
        vmatInput.sourceVmatFile = Core::Path::FilesystemPath(absPath);

        if (!materialsIndices.isEmpty()) {
            int primaryIdx = materialsIndices.last();
            for (const int idx : materialsIndices) {
                const QString candidateKey = normalizeSearchRoot(parts.mid(0, idx).join(u'/')).toLower();
                if (!destContentKey.isEmpty() && candidateKey == destContentKey) {
                    primaryIdx = idx;
                    break;
                }
            }

            QSet<QString> seenTexRoots;
            auto pushTexRoot = [&](const QString& candidate) {
                const QString normRoot = normalizeSearchRoot(candidate);
                const QString key = normRoot.toLower();
                if (!normRoot.isEmpty() && !seenTexRoots.contains(key)) {
                    seenTexRoots.insert(key);
                    vmatInput.textureRoots.emplace_back(normRoot);
                }
            };
            pushTexRoot(parts.mid(0, primaryIdx).join(u'/'));
            for (int k = materialsIndices.size() - 1; k >= 0; --k) {
                const int idx = materialsIndices.at(k);
                if (idx != primaryIdx) {
                    pushTexRoot(parts.mid(0, idx).join(u'/'));
                }
            }

            vmatInput.canonicalVmatRelPath = parts.mid(primaryIdx).join(u'/').toLower();
        } else {
            const QFileInfo fi(absPath);
            const QString parentDir = normalizeSearchRoot(fi.absolutePath());
            if (!parentDir.isEmpty()) {
                vmatInput.virtualMaterialRoots.emplace_back(parentDir);
            }

            const QString lowerName = fi.fileName().toLower();
            QString relPath = QStringLiteral("materials/%1").arg(lowerName);
            if (seenVmatRelPaths.contains(relPath)) {
                const QString folderTag = QFileInfo(parentDir).fileName().toLower();
                const QString basePrefix = folderTag.isEmpty()
                    ? QStringLiteral("materials")
                    : QStringLiteral("materials/%1").arg(folderTag);
                relPath = QStringLiteral("%1/%2").arg(basePrefix, lowerName);
                int suffix = 1;
                while (seenVmatRelPaths.contains(relPath)) {
                    relPath = QStringLiteral("%1/%2_%3.vmat")
                                  .arg(basePrefix, fi.completeBaseName().toLower())
                                  .arg(suffix++);
                }
            }

            vmatInput.canonicalVmatRelPath = relPath;
            context.warning(
                MaterialConvertService::tr(
                    "VMAT '%1' is outside a 'materials/' folder; mapping as '%2' and treating its directory as a virtual materials root")
                    .arg(absPath, relPath));
        }

        const QString stem = normalizeMaterialStem(vmatInput.canonicalVmatRelPath);
        if (!stem.isEmpty() && seenVmtStems.contains(stem)) {
            context.info(
                MaterialConvertService::tr(
                    "Skipping VMAT '%1': superseded by source VMT at '%2'")
                    .arg(absPath, stem + QStringLiteral(".vmt")));
            continue;
        }

        if (seenVmatRelPaths.contains(vmatInput.canonicalVmatRelPath)) {
            continue;
        }
        seenVmatRelPaths.insert(vmatInput.canonicalVmatRelPath);
        options.legacyVmatInputs.push_back(std::move(vmatInput));
    }
}

MaterialConvertResultDTO toApplicationResult(const Workflow::Material::MaterialConvertResult& wfResult)
{
    MaterialConvertResultDTO dto;
    dto.totalRequested = wfResult.totalRequested;
    dto.convertedMaterials = wfResult.convertedMaterials;
    dto.convertedSprites = wfResult.convertedSprites;
    dto.convertedSkyboxes = wfResult.convertedSkyboxes;
    dto.skippedNative = wfResult.skippedNative;
    dto.skippedUnsupported = wfResult.skippedUnsupported;
    dto.failedCount = wfResult.failedCount;
    dto.compiledCount = wfResult.compiledCount;
    dto.generatedFiles = wfResult.generatedFiles;
    dto.compiledAssetPaths = wfResult.compiledAssetPaths;
    dto.warnings = wfResult.warnings;
    dto.errors = wfResult.errors;
    return dto;
}

Core::Result<MaterialConvertResultDTO> executeConversionInternal(
    const std::shared_ptr<Common::ImportPrerequisiteService>& prereqService,
    const MaterialConvertRequest& request,
    const Workflow::Common::ImportContext& context)
{
    if (!prereqService) {
        return Core::Result<MaterialConvertResultDTO>::failure(
            Core::Error::ErrorCode::InvalidState,
            MaterialConvertService::tr("Prerequisite service is unavailable"));
    }

    const bool requireSource1 = requestRequiresSource1(request);
    auto prereqResult = prereqService->prepare(request, context, requireSource1);
    if (!prereqResult.isSuccess()) {
        return prereqResult.propagateNonSuccess<MaterialConvertResultDTO>();
    }

    const auto& base = prereqResult.value();
    const Core::Path::FilesystemPath cs2BasePath(base.cs2BaseDir);

    Workflow::Material::MaterialConvertOptions options;
    if (!base.source1GameDir.isEmpty()) {
        options.searchTargets = resolveSearchTargets(base);
    }
    options.destContentDir = base.destContentDir;
    options.cs2BaseDir = cs2BasePath;
    options.vpkIndex = base.vpkIndex;
    options.cs2Index = base.cs2Index;
    options.archivePool = nullptr;
    options.materialRelativePaths = request.materialRelativePaths;
    if (!request.regularMaterialsOnly) {
        options.explicitSpriteVmtPaths = request.explicitSpriteVmtPaths;
    }
    if (!request.regularMaterialsOnly || request.allowExplicitSkyboxes) {
        options.skyboxNames = request.skyboxNames;
    }
    for (const QString& packPath : request.extraPackArchives) {
        if (!packPath.isEmpty()) {
            options.extraPackArchives.emplace_back(packPath);
        }
    }
    options.translatePolicy.detailMode = request.preserveDetailViaComplex
        ? Domain::Material::DetailHandlingMode::PreserveViaComplex
        : Domain::Material::DetailHandlingMode::BakeToEnvironment;
    options.overwriteNativeAssets = request.overwriteNativeAssets;
    options.compileResources = request.compileResources;
    options.cleanupOnFailure = true;
    options.regularMaterialsOnly = request.regularMaterialsOnly;
    options.allowExplicitSkyboxes = request.allowExplicitSkyboxes;

    resolveLocalMaterialInputs(request.sourceMaterialPaths, options, context);

    const int totalItems = options.materialRelativePaths.size()
        + options.legacyVmatInputs.size()
        + options.explicitSpriteVmtPaths.size()
        + options.skyboxNames.size();
    if (totalItems == 0) {
        return Core::Result<MaterialConvertResultDTO>::failure(
            Core::Error::ErrorCode::InvalidPath,
            MaterialConvertService::tr("No valid source VMT or legacy VMAT files specified"));
    }

    context.info(MaterialConvertService::tr("Starting material conversion for addon '%1' (%2 item(s))")
                     .arg(base.addonName)
                     .arg(totalItems));

    Workflow::Material::MaterialConvertWorkflow workflow;
    auto wfResult = workflow.execute(options, context);
    if (wfResult.isCancelled()) {
        context.info(MaterialConvertService::tr("Material conversion workflow was cancelled"));
    } else if (wfResult.isSkipped()) {
        context.info(MaterialConvertService::tr("Material conversion workflow was skipped: %1")
                         .arg(wfResult.message()));
    }
    return wfResult.map(toApplicationResult);
}

} // namespace

std::shared_ptr<MaterialConvertService> MaterialConvertService::create(
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService)
{
    return std::make_shared<MaterialConvertService>(PassKey{}, std::move(prerequisiteService));
}

MaterialConvertService::MaterialConvertService(
    PassKey,
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService)
    : QObject(nullptr)
    , m_prerequisiteService(prerequisiteService
          ? std::move(prerequisiteService)
          : std::make_shared<Common::ImportPrerequisiteService>(nullptr, Package::VpkIndexService::create()))
{
}

MaterialConvertService::~MaterialConvertService()
{
    cancelCurrentConversion();
    cancelCurrentMapScan();
    cancelCurrentSourceScan();
}

Async::TaskHandle MaterialConvertService::convertMaterialsAsync(
    const MaterialConvertRequest& request,
    ConvertCallback callback)
{
    return m_convertSlot.launch<MaterialConvertResultDTO>(
        this,
        tr("MaterialConvertService instance must be managed by std::shared_ptr to start async operations"),
        tr("Another material conversion operation is already in progress"),
        tr("Failed to start async material conversion task"),
        [](MaterialConvertService& svc, bool busy) { emit svc.isConvertingChanged(busy); },
        [request](const std::shared_ptr<MaterialConvertService>& self, auto completionCallback) {
            const MaterialConvertRequest cleanedRequest = sanitizeRequest(request);
            const bool runSkyboxes = !cleanedRequest.regularMaterialsOnly || cleanedRequest.allowExplicitSkyboxes;
            const int totalItems = cleanedRequest.sourceMaterialPaths.size()
                + cleanedRequest.materialRelativePaths.size()
                + (cleanedRequest.regularMaterialsOnly ? 0 : cleanedRequest.explicitSpriteVmtPaths.size())
                + (runSkyboxes ? cleanedRequest.skyboxNames.size() : 0);

            QString logBaseName = QStringLiteral("materials_batch");
            QString taskName;
            if (totalItems == 1) {
                QString singleItem;
                if (!cleanedRequest.sourceMaterialPaths.isEmpty()) {
                    singleItem = cleanedRequest.sourceMaterialPaths.first();
                } else if (!cleanedRequest.materialRelativePaths.isEmpty()) {
                    singleItem = cleanedRequest.materialRelativePaths.first();
                } else if (!cleanedRequest.explicitSpriteVmtPaths.isEmpty()) {
                    singleItem = cleanedRequest.explicitSpriteVmtPaths.first();
                } else if (!cleanedRequest.skyboxNames.isEmpty()) {
                    singleItem = cleanedRequest.skyboxNames.first();
                }
                const QFileInfo fi(singleItem);
                const QString displayName = fi.fileName().isEmpty() ? singleItem : fi.fileName();
                if (!fi.completeBaseName().isEmpty()) {
                    logBaseName = fi.completeBaseName();
                }
                taskName = tr("Convert Material: %1").arg(displayName);
            } else {
                taskName = tr("Convert Materials (%1 items)").arg(totalItems);
            }

            auto worker = [self, cleanedRequest](
                              std::shared_ptr<Core::Logging::TaskLoggingContext> taskCtx,
                              Core::Async::CancellationToken token) -> Core::Result<MaterialConvertResultDTO> {
                Workflow::Common::ImportContext ctx(taskCtx.get(), std::move(token));
                std::shared_ptr<Common::ImportPrerequisiteService> prereq;
                {
                    std::lock_guard<std::mutex> lock(self->m_mutex);
                    prereq = self->m_prerequisiteService;
                }
                return executeConversionInternal(prereq, cleanedRequest, ctx);
            };

            return Async::AsyncTaskRunner::runWorkflowTask<MaterialConvertResultDTO>(
                taskName,
                logBaseName,
                self.get(),
                std::move(worker),
                std::move(completionCallback),
                QThreadPool::globalInstance());
        },
        std::move(callback));
}

void MaterialConvertService::cancelCurrentConversion()
{
    m_convertSlot.cancel();
}

void MaterialConvertService::cancelCurrentMapScan()
{
    m_mapScanSlot.cancel();
}

void MaterialConvertService::cancelCurrentSourceScan()
{
    m_sourceScanSlot.cancel();
}

bool MaterialConvertService::isConverting() const noexcept
{
    return m_convertSlot.isActive();
}

bool MaterialConvertService::isScanningMap() const noexcept
{
    return m_mapScanSlot.isActive();
}

bool MaterialConvertService::isScanningSources() const noexcept
{
    return m_sourceScanSlot.isActive();
}

Async::TaskHandle MaterialConvertService::scanMapMaterialsAsync(
    const MapMaterialScanRequest& request,
    MapScanCallback callback)
{
    return m_mapScanSlot.launch<MapMaterialScanResultDTO>(
        this,
        tr("MaterialConvertService instance must be managed by std::shared_ptr to start async operations"),
        tr("Another map material scan is already in progress"),
        tr("Failed to start map material scan"),
        [](MaterialConvertService& svc, bool busy) { emit svc.isScanningMapChanged(busy); },
        [request](const std::shared_ptr<MaterialConvertService>& self, auto completionCallback) {
            MapMaterialScanRequest cleaned;
            cleaned.mapPaths = cleanLocalPathList(request.mapPaths);
            cleaned.source1GameDir = Environment::GameEnvironmentService::cleanPath(request.source1GameDir);
            cleaned.s1GameInfoDir = Environment::GameEnvironmentService::cleanPath(request.s1GameInfoDir);

            auto worker = [cleaned](
                              const Async::SystemTaskLog& sysLog,
                              Core::Async::CancellationToken token) -> Core::Result<MapMaterialScanResultDTO> {
                Domain::Map::MapMaterialScanOptions scanOpts;
                scanOpts.token = token;
                scanOpts.instanceSearchDirs = collectMapsSearchDirs(cleaned.s1GameInfoDir, cleaned.source1GameDir);

                QSet<QString> seenMaterials;
                QSet<QString> seenSkyboxes;
                auto res = runMapBatchScan<MapMaterialScanResultDTO>(
                    cleaned.mapPaths,
                    tr("No map files were specified"),
                    tr("Map material scan was cancelled"),
                    tr("Failed to scan selected map files"),
                    sysLog,
                    token,
                    [&](const Core::Path::FilesystemPath& mapPath) {
                        return Domain::Map::MapAssetScanner::scanMaterials(mapPath, scanOpts);
                    },
                    [&](const Domain::Map::MapMaterialScanResult& single, MapMaterialScanResultDTO& dto) {
                        for (const QString& mat : single.materialRelativePaths) {
                            if (!seenMaterials.contains(mat)) {
                                seenMaterials.insert(mat);
                                dto.materialRelativePaths.append(mat);
                            }
                        }
                        for (const QString& sky : single.skyboxNames) {
                            if (!seenSkyboxes.contains(sky)) {
                                seenSkyboxes.insert(sky);
                                dto.skyboxNames.append(sky);
                            }
                        }
                    });
                if (res.isSuccess()) {
                    const auto& dto = res.value();
                    sysLog.info(QStringLiteral("Scanned %1 map(s): %2 material(s), %3 skybox(es), %4 BSP pack(s)")
                        .arg(dto.scannedMapCount)
                        .arg(dto.materialRelativePaths.size())
                        .arg(dto.skyboxNames.size())
                        .arg(dto.extraPackArchives.size()));
                }
                return res;
            };

            return Async::AsyncTaskRunner::runSystemTask<MapMaterialScanResultDTO>(
                QStringLiteral("Scan Map Materials"),
                self.get(),
                std::move(worker),
                std::move(completionCallback),
                QThreadPool::globalInstance());
        },
        std::move(callback));
}

Async::TaskHandle MaterialConvertService::scanMaterialSourcesAsync(
    const MaterialSourceScanRequest& request,
    SourceScanCallback callback)
{
    return m_sourceScanSlot.launch<MaterialSourceScanResultDTO>(
        this,
        tr("MaterialConvertService instance must be managed by std::shared_ptr to start async operations"),
        tr("Another material source scan is already in progress"),
        tr("Failed to start material source scan"),
        [](MaterialConvertService& svc, bool busy) { emit svc.isScanningSourcesChanged(busy); },
        [request](const std::shared_ptr<MaterialConvertService>& self, auto completionCallback) {
            const QStringList cleanedPaths = cleanLocalPathList(request.rawPaths);

            auto worker = [cleanedPaths](
                              const Async::SystemTaskLog& sysLog,
                              Core::Async::CancellationToken token) -> Core::Result<MaterialSourceScanResultDTO> {
                bool cancelled = false;
                const QStringList discovered = Core::FileSystem::FileSystem::collectFilesByExtension(
                    cleanedPaths,
                    {QStringLiteral(".vmt"), QStringLiteral(".vmat")},
                    token,
                    &cancelled,
                    /*nativeSeparators=*/true);
                if (cancelled || token.isCancelled()) {
                    return Core::Result<MaterialSourceScanResultDTO>::cancelled(
                        tr("Material source scan was cancelled"));
                }

                MaterialSourceScanResultDTO dto;
                for (const QString& nativePath : discovered) {
                    if (token.isCancelled()) {
                        return Core::Result<MaterialSourceScanResultDTO>::cancelled(
                            tr("Material source scan was cancelled"));
                    }
                    if (nativePath.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)) {
                        dto.acceptedPaths.append(nativePath);
                    } else if (nativePath.endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
                        if (isEligibleLegacyVmatFile(nativePath)) {
                            dto.acceptedPaths.append(nativePath);
                        } else {
                            dto.filteredVmatCount += 1;
                        }
                    }
                }

                sysLog.info(QStringLiteral("Scanned material sources: %1 accepted, %2 VMAT(s) filtered")
                                .arg(dto.acceptedPaths.size())
                                .arg(dto.filteredVmatCount));

                return Core::Result<MaterialSourceScanResultDTO>::success(std::move(dto));
            };

            return Async::AsyncTaskRunner::runSystemTask<MaterialSourceScanResultDTO>(
                QStringLiteral("Scan Material Sources"),
                self.get(),
                std::move(worker),
                std::move(completionCallback),
                QThreadPool::globalInstance());
        },
        std::move(callback));
}

std::shared_ptr<Common::ImportPrerequisiteService> MaterialConvertService::prerequisiteService() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_prerequisiteService;
}

void MaterialConvertService::setPrerequisiteService(
    std::shared_ptr<Common::ImportPrerequisiteService> service)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_prerequisiteService = service
        ? std::move(service)
        : std::make_shared<Common::ImportPrerequisiteService>();
}

} // namespace Application::Material
