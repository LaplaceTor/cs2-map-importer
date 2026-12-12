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
#include "Application/Environment/GameEnvironmentService.h"
#include "Application/Package/VpkIndexService.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/FileSystem.h"
#include "Core/Logging/TaskLoggingContext.h"
#include "Domain/Game/GameInstallationResolver.h"
#include "Domain/Map/MapAssetScanner.h"
#include "Domain/Material/VmtParser.h"
#include "Workflow/Common/ImportContext.h"
#include "Workflow/Material/MaterialConvertOptions.h"
#include "Workflow/Material/MaterialConvertWorkflow.h"

namespace Application::Material {

namespace {

QStringList cleanRelativeList(const QStringList& rawItems)
{
    QStringList cleaned;
    cleaned.reserve(rawItems.size());
    for (const QString& item : rawItems) {
        const QString trimmed = item.trimmed();
        if (!trimmed.isEmpty()) {
            cleaned.append(trimmed);
        }
    }
    return cleaned;
}

QStringList cleanLocalPathList(const QStringList& rawItems)
{
    QStringList cleaned;
    QSet<QString> seen;
    cleaned.reserve(rawItems.size());
    for (const QString& item : rawItems) {
        const QString path = Environment::GameEnvironmentService::cleanPath(item);
        if (path.isEmpty()) {
            continue;
        }
        const QString key = path.toLower();
        if (!seen.contains(key)) {
            seen.insert(key);
            cleaned.append(path);
        }
    }
    return cleaned;
}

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

QString normalizeSearchRoot(QString root)
{
    root.replace(u'\\', u'/');
    while (root.size() > 3 && root.endsWith(u'/')) {
        root.chop(1);
    }
    if (root.size() == 2 && root.at(0).isLetter() && root.at(1) == u':') {
        root.append(u'/');
    }
    return root;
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
    QString norm = relPath.trimmed();
    norm.replace(u'\\', u'/');
    while (norm.startsWith(u'/')) {
        norm.remove(0, 1);
    }
    norm = norm.toLower();
    if (norm.isEmpty()) {
        return {};
    }
    if (!norm.startsWith(QStringLiteral("materials/"))) {
        norm.prepend(QStringLiteral("materials/"));
    }
    if (norm.endsWith(QStringLiteral(".vmt"))) {
        norm.chop(4);
    } else if (norm.endsWith(QStringLiteral(".vmat"))) {
        norm.chop(5);
    }
    return norm;
}

bool requestRequiresSource1(const MaterialConvertRequest& request)
{
    if (!request.materialRelativePaths.isEmpty()
        || !request.explicitSpriteVmtPaths.isEmpty()
        || !request.skyboxNames.isEmpty()
        || !request.extraPackArchives.isEmpty()) {
        return true;
    }

    bool sawAnyVmat = false;
    for (const QString& rawPath : request.sourceMaterialPaths) {
        const QFileInfo fi(rawPath);
        if (!fi.exists()) {
            continue;
        }
        if (fi.isFile()) {
            const QString lower = fi.fileName().toLower();
            if (lower.endsWith(QStringLiteral(".vmat"))) {
                sawAnyVmat = true;
            } else {
                return true;
            }
        } else if (fi.isDir()) {
            QDirIterator it(fi.absoluteFilePath(), QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString f = it.next();
                if (f.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)) {
                    return true;
                }
                if (f.endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
                    sawAnyVmat = true;
                }
            }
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
        if (fi.isDir()) {
            QStringList dirMatches;
            QDirIterator it(fi.absoluteFilePath(), QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString f = it.next();
                if (f.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)
                    || f.endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
                    dirMatches.append(f);
                }
            }
            dirMatches.sort(Qt::CaseInsensitive);
            for (const QString& f : dirMatches) {
                pushFile(f);
            }
        } else if (fi.isFile()) {
            if (!fi.fileName().endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)
                && !fi.fileName().endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
                context.warning(MaterialConvertService::tr("Ignoring unsupported source file: %1").arg(rawPath));
                continue;
            }
            pushFile(fi.absoluteFilePath());
        }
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

std::vector<Domain::Game::SearchTarget> resolveSearchTargets(const Common::ValidatedBaseImport& base)
{
    const Core::Path::FilesystemPath gameInfoDir(base.s1GameInfoDir);
    auto inspectResult = Domain::Game::GameInstallationResolver::inspectGameInfo(gameInfoDir);
    if (inspectResult.isSuccess() && !inspectResult.value().gameInfo.searchTargets().empty()) {
        return inspectResult.value().gameInfo.searchTargets();
    }

    std::vector<Domain::Game::SearchTarget> fallbackTargets;
    if (gameInfoDir.isValid()) {
        fallbackTargets.push_back(Domain::Game::SearchTarget::makeDirectory(gameInfoDir));
    }
    const Core::Path::FilesystemPath source1Dir(base.source1GameDir);
    if (source1Dir.isValid() && source1Dir.toString().compare(gameInfoDir.toString(), Qt::CaseInsensitive) != 0) {
        fallbackTargets.push_back(Domain::Game::SearchTarget::makeDirectory(source1Dir));
    }
    return fallbackTargets;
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
        if (prereqResult.isCancelled()) {
            return Core::Result<MaterialConvertResultDTO>::cancelled(prereqResult.message());
        }
        if (prereqResult.isSkipped()) {
            return Core::Result<MaterialConvertResultDTO>::skipped(prereqResult.message());
        }
        return Core::Result<MaterialConvertResultDTO>::failure(prereqResult.error(), prereqResult.message());
    }

    const auto& base = prereqResult.value();
    const Core::Path::FilesystemPath cs2BasePath(base.cs2BaseDir);
    const Core::Path::FilesystemPath addonsRoot = cs2BasePath / QStringLiteral("content/csgo_addons");
    const auto resolvedContentDir = addonsRoot.resolveBelow(base.addonName);
    if (!resolvedContentDir.has_value()) {
        return Core::Result<MaterialConvertResultDTO>::failure(
            Core::Error::ErrorCode::InvalidPath,
            MaterialConvertService::tr("Invalid target addon name: %1").arg(base.addonName));
    }

    Workflow::Material::MaterialConvertOptions options;
    if (!base.source1GameDir.isEmpty()) {
        options.searchTargets = resolveSearchTargets(base);
    }
    options.destContentDir = *resolvedContentDir;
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
        return Core::Result<MaterialConvertResultDTO>::cancelled(wfResult.message());
    }

    if (wfResult.isSkipped()) {
        context.info(MaterialConvertService::tr("Material conversion workflow was skipped: %1")
                         .arg(wfResult.message()));
        return Core::Result<MaterialConvertResultDTO>::skipped(wfResult.message());
    }

    if (wfResult.isSuccess()) {
        return Core::Result<MaterialConvertResultDTO>::success(
            toApplicationResult(wfResult.value()),
            wfResult.message());
    }

    if (wfResult.hasValue()) {
        return Core::Result<MaterialConvertResultDTO>::failure(
            wfResult.error(),
            wfResult.message(),
            toApplicationResult(wfResult.value()));
    }

    return Core::Result<MaterialConvertResultDTO>::failure(wfResult.error(), wfResult.message());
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
    // 1. Safe shared ownership check BEFORE modifying any state:
    auto self = weak_from_this().lock();
    if (!self) {
        if (callback) {
            callback(Core::Result<MaterialConvertResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("MaterialConvertService instance must be managed by std::shared_ptr to start async operations")));
        }
        return Async::TaskHandle{};
    }

    // 2. Reject overlapping conversions atomically:
    bool expected = false;
    if (!m_isConverting.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        if (callback) {
            callback(Core::Result<MaterialConvertResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("Another material conversion operation is already in progress")));
        }
        return Async::TaskHandle{};
    }

    QMetaObject::invokeMethod(
        self.get(),
        [self]() { emit self->isConvertingChanged(true); },
        Qt::QueuedConnection);

    // RAII scope guard rolls back state and notifies on QObject thread if dispatch throws.
    auto launchGuard = qScopeGuard([self]() {
        if (self->m_isConverting.exchange(false, std::memory_order_acq_rel)) {
            {
                std::lock_guard<std::mutex> lock(self->m_mutex);
                self->m_activeTaskHandle = Async::TaskHandle{};
            }
            QMetaObject::invokeMethod(
                self.get(),
                [self]() { emit self->isConvertingChanged(false); },
                Qt::QueuedConnection);
        }
    });

    try {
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

        auto completionCallback = [self, cb = callback](
                                      const Core::Result<MaterialConvertResultDTO>& result) {
            if (self->m_isConverting.exchange(false, std::memory_order_acq_rel)) {
                {
                    std::lock_guard<std::mutex> lock(self->m_mutex);
                    self->m_activeTaskHandle = Async::TaskHandle{};
                }
                QMetaObject::invokeMethod(
                    self.get(),
                    [self]() { emit self->isConvertingChanged(false); },
                    Qt::QueuedConnection);
            }
            if (cb) {
                cb(result);
            }
        };

        Async::TaskHandle handle = Async::AsyncTaskRunner::runWorkflowTask<MaterialConvertResultDTO>(
            taskName,
            logBaseName,
            self.get(),
            std::move(worker),
            std::move(completionCallback),
            QThreadPool::globalInstance());

        // AsyncTaskRunner now guarantees completionCallback invocation, so dismiss launchGuard.
        launchGuard.dismiss();

        if (handle.isValid()) {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_isConverting.load(std::memory_order_acquire)) {
                m_activeTaskHandle = handle;
            }
        }

        return handle;
    } catch (const std::exception& ex) {
        if (callback) {
            callback(Core::Result<MaterialConvertResultDTO>::failure(
                Core::Error::ErrorCode::OperationFailed,
                tr("Failed to start async material conversion task: %1").arg(QString::fromUtf8(ex.what()))));
        }
        return Async::TaskHandle{};
    } catch (...) {
        if (callback) {
            callback(Core::Result<MaterialConvertResultDTO>::failure(
                Core::Error::ErrorCode::Unknown,
                tr("Failed to start async material conversion task due to an unknown exception")));
        }
        return Async::TaskHandle{};
    }
}

void MaterialConvertService::cancelCurrentConversion()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_activeTaskHandle.isValid()) {
        m_activeTaskHandle.cancel();
    }
}

void MaterialConvertService::cancelCurrentMapScan()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_activeScanHandle.isValid()) {
        m_activeScanHandle.cancel();
    }
}

void MaterialConvertService::cancelCurrentSourceScan()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_activeSourceScanHandle.isValid()) {
        m_activeSourceScanHandle.cancel();
    }
}

bool MaterialConvertService::isConverting() const noexcept
{
    return m_isConverting.load(std::memory_order_acquire);
}

bool MaterialConvertService::isScanningMap() const noexcept
{
    return m_isScanningMap.load(std::memory_order_acquire);
}

bool MaterialConvertService::isScanningSources() const noexcept
{
    return m_isScanningSources.load(std::memory_order_acquire);
}

Async::TaskHandle MaterialConvertService::scanMapMaterialsAsync(
    const MapMaterialScanRequest& request,
    MapScanCallback callback)
{
    auto self = weak_from_this().lock();
    if (!self) {
        if (callback) {
            callback(Core::Result<MapMaterialScanResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("MaterialConvertService instance must be managed by std::shared_ptr to start async operations")));
        }
        return Async::TaskHandle{};
    }

    bool expected = false;
    if (!m_isScanningMap.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        if (callback) {
            callback(Core::Result<MapMaterialScanResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("Another map material scan is already in progress")));
        }
        return Async::TaskHandle{};
    }

    QMetaObject::invokeMethod(
        self.get(),
        [self]() { emit self->isScanningMapChanged(true); },
        Qt::QueuedConnection);

    auto launchGuard = qScopeGuard([self]() {
        if (self->m_isScanningMap.exchange(false, std::memory_order_acq_rel)) {
            {
                std::lock_guard<std::mutex> lock(self->m_mutex);
                self->m_activeScanHandle = Async::TaskHandle{};
            }
            QMetaObject::invokeMethod(
                self.get(),
                [self]() { emit self->isScanningMapChanged(false); },
                Qt::QueuedConnection);
        }
    });

    try {
        MapMaterialScanRequest cleaned;
        cleaned.mapPaths = cleanLocalPathList(request.mapPaths);
        cleaned.source1GameDir = Environment::GameEnvironmentService::cleanPath(request.source1GameDir);
        cleaned.s1GameInfoDir = Environment::GameEnvironmentService::cleanPath(request.s1GameInfoDir);

        auto worker = [cleaned](
                          const Async::SystemTaskLog& sysLog,
                          Core::Async::CancellationToken token) -> Core::Result<MapMaterialScanResultDTO> {
            if (cleaned.mapPaths.isEmpty()) {
                return Core::Result<MapMaterialScanResultDTO>::failure(
                    Core::Error::ErrorCode::InvalidArgument,
                    tr("No map files were specified"));
            }

            Domain::Map::MapMaterialScanOptions scanOpts;
            scanOpts.token = token;

            QSet<QString> seenInstanceDirs;
            auto appendMapsDir = [&](const QString& baseDir) {
                if (baseDir.isEmpty()) {
                    return;
                }
                const Core::Path::FilesystemPath mapsDir =
                    Core::Path::FilesystemPath(baseDir) / QStringLiteral("maps");
                if (mapsDir.exists() && mapsDir.isDirectory()) {
                    const QString key = normalizeSearchRoot(mapsDir.toString()).toLower();
                    if (!seenInstanceDirs.contains(key)) {
                        seenInstanceDirs.insert(key);
                        scanOpts.instanceSearchDirs.push_back(mapsDir);
                    }
                }
            };
            appendMapsDir(cleaned.s1GameInfoDir);
            appendMapsDir(cleaned.source1GameDir);

            MapMaterialScanResultDTO dto;
            QSet<QString> seenMaterials;
            QSet<QString> seenSkyboxes;
            QSet<QString> seenPacks;
            QString firstErrorMsg;
            Core::Error::Error firstError;

            for (const QString& mapPath : cleaned.mapPaths) {
                if (token.isCancelled()) {
                    return Core::Result<MapMaterialScanResultDTO>::cancelled(
                        tr("Map material scan was cancelled"));
                }

                auto scanRes = Domain::Map::MapAssetScanner::scanMaterials(
                    Core::Path::FilesystemPath(mapPath),
                    scanOpts);
                if (scanRes.isCancelled()) {
                    return Core::Result<MapMaterialScanResultDTO>::cancelled(scanRes.message());
                }
                if (scanRes.isFailure()) {
                    const QString warn = tr("Failed to scan map '%1': %2").arg(mapPath, scanRes.message());
                    sysLog.warning(warn);
                    dto.warnings.append(warn);
                    if (firstErrorMsg.isEmpty()) {
                        firstErrorMsg = scanRes.message();
                        firstError = scanRes.error();
                    }
                    continue;
                }

                const auto& single = scanRes.value();
                dto.scannedMapCount += 1;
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
                for (const QString& w : single.warnings) {
                    dto.warnings.append(w);
                    sysLog.warning(w);
                }
                if (single.isBsp) {
                    const QString packKey = mapPath.toLower();
                    if (!seenPacks.contains(packKey)) {
                        seenPacks.insert(packKey);
                        dto.extraPackArchives.append(mapPath);
                    }
                }
            }

            if (dto.scannedMapCount == 0) {
                return Core::Result<MapMaterialScanResultDTO>::failure(
                    firstError.isSuccess() ? Core::Error::Error(Core::Error::ErrorCode::OperationFailed, firstErrorMsg) : firstError,
                    firstErrorMsg.isEmpty() ? tr("Failed to scan selected map files") : firstErrorMsg);
            }

            sysLog.info(QStringLiteral("Scanned %1 map(s): %2 material(s), %3 skybox(es), %4 BSP pack(s)")
                .arg(dto.scannedMapCount)
                .arg(dto.materialRelativePaths.size())
                .arg(dto.skyboxNames.size())
                .arg(dto.extraPackArchives.size()));

            return Core::Result<MapMaterialScanResultDTO>::success(std::move(dto));
        };

        auto completionCallback = [self, cb = std::move(callback)](
                                      const Core::Result<MapMaterialScanResultDTO>& result) {
            if (self->m_isScanningMap.exchange(false, std::memory_order_acq_rel)) {
                {
                    std::lock_guard<std::mutex> lock(self->m_mutex);
                    self->m_activeScanHandle = Async::TaskHandle{};
                }
                QMetaObject::invokeMethod(
                    self.get(),
                    [self]() { emit self->isScanningMapChanged(false); },
                    Qt::QueuedConnection);
            }
            if (cb) {
                cb(result);
            }
        };

        Async::TaskHandle handle = Async::AsyncTaskRunner::runSystemTask<MapMaterialScanResultDTO>(
            QStringLiteral("Scan Map Materials"),
            self.get(),
            std::move(worker),
            std::move(completionCallback),
            QThreadPool::globalInstance());

        launchGuard.dismiss();

        if (handle.isValid()) {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_isScanningMap.load(std::memory_order_acquire)) {
                m_activeScanHandle = handle;
            }
        }
        return handle;
    } catch (const std::exception& ex) {
        if (callback) {
            callback(Core::Result<MapMaterialScanResultDTO>::failure(
                Core::Error::ErrorCode::OperationFailed,
                tr("Failed to start map material scan: %1").arg(QString::fromUtf8(ex.what()))));
        }
        return Async::TaskHandle{};
    } catch (...) {
        if (callback) {
            callback(Core::Result<MapMaterialScanResultDTO>::failure(
                Core::Error::ErrorCode::Unknown,
                tr("Failed to start map material scan due to an unknown exception")));
        }
        return Async::TaskHandle{};
    }
}

Async::TaskHandle MaterialConvertService::scanMaterialSourcesAsync(
    const MaterialSourceScanRequest& request,
    SourceScanCallback callback)
{
    auto self = weak_from_this().lock();
    if (!self) {
        if (callback) {
            callback(Core::Result<MaterialSourceScanResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("MaterialConvertService instance must be managed by std::shared_ptr to start async operations")));
        }
        return Async::TaskHandle{};
    }

    bool expected = false;
    if (!m_isScanningSources.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        if (callback) {
            callback(Core::Result<MaterialSourceScanResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("Another material source scan is already in progress")));
        }
        return Async::TaskHandle{};
    }

    QMetaObject::invokeMethod(
        self.get(),
        [self]() { emit self->isScanningSourcesChanged(true); },
        Qt::QueuedConnection);

    auto launchGuard = qScopeGuard([self]() {
        if (self->m_isScanningSources.exchange(false, std::memory_order_acq_rel)) {
            {
                std::lock_guard<std::mutex> lock(self->m_mutex);
                self->m_activeSourceScanHandle = Async::TaskHandle{};
            }
            QMetaObject::invokeMethod(
                self.get(),
                [self]() { emit self->isScanningSourcesChanged(false); },
                Qt::QueuedConnection);
        }
    });

    try {
        const QStringList cleanedPaths = cleanLocalPathList(request.rawPaths);

        auto worker = [cleanedPaths](
                          const Async::SystemTaskLog& sysLog,
                          Core::Async::CancellationToken token) -> Core::Result<MaterialSourceScanResultDTO> {
            MaterialSourceScanResultDTO dto;
            QSet<QString> seen;

            auto considerFile = [&](const QString& absFilePath) -> bool {
                if (token.isCancelled()) {
                    return false;
                }
                const QString nativePath = QDir::toNativeSeparators(QDir::cleanPath(absFilePath));
                const QString key = nativePath.toLower();
                if (seen.contains(key)) {
                    return true;
                }

                if (key.endsWith(QStringLiteral(".vmt"))) {
                    seen.insert(key);
                    dto.acceptedPaths.append(nativePath);
                } else if (key.endsWith(QStringLiteral(".vmat"))) {
                    seen.insert(key);
                    if (isEligibleLegacyVmatFile(absFilePath)) {
                        dto.acceptedPaths.append(nativePath);
                    } else {
                        dto.filteredVmatCount += 1;
                    }
                }
                return true;
            };

            for (const QString& rawPath : cleanedPaths) {
                if (token.isCancelled()) {
                    return Core::Result<MaterialSourceScanResultDTO>::cancelled(
                        tr("Material source scan was cancelled"));
                }

                const QFileInfo fi(rawPath);
                if (!fi.exists()) {
                    continue;
                }

                if (fi.isFile()) {
                    if (!considerFile(fi.absoluteFilePath())) {
                        return Core::Result<MaterialSourceScanResultDTO>::cancelled(
                            tr("Material source scan was cancelled"));
                    }
                } else if (fi.isDir()) {
                    QStringList dirMatches;
                    QDirIterator it(fi.absoluteFilePath(), QDir::Files, QDirIterator::Subdirectories);
                    while (it.hasNext()) {
                        if (token.isCancelled()) {
                            return Core::Result<MaterialSourceScanResultDTO>::cancelled(
                                tr("Material source scan was cancelled"));
                        }
                        const QString candidate = it.next();
                        if (candidate.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)
                            || candidate.endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
                            dirMatches.append(candidate);
                        }
                    }
                    dirMatches.sort(Qt::CaseInsensitive);
                    for (const QString& candidate : dirMatches) {
                        if (!considerFile(candidate)) {
                            return Core::Result<MaterialSourceScanResultDTO>::cancelled(
                                tr("Material source scan was cancelled"));
                        }
                    }
                }
            }

            sysLog.info(QStringLiteral("Scanned material sources: %1 accepted, %2 VMAT(s) filtered")
                            .arg(dto.acceptedPaths.size())
                            .arg(dto.filteredVmatCount));

            return Core::Result<MaterialSourceScanResultDTO>::success(std::move(dto));
        };

        auto completionCallback = [self, cb = std::move(callback)](
                                      const Core::Result<MaterialSourceScanResultDTO>& result) {
            if (self->m_isScanningSources.exchange(false, std::memory_order_acq_rel)) {
                {
                    std::lock_guard<std::mutex> lock(self->m_mutex);
                    self->m_activeSourceScanHandle = Async::TaskHandle{};
                }
                QMetaObject::invokeMethod(
                    self.get(),
                    [self]() { emit self->isScanningSourcesChanged(false); },
                    Qt::QueuedConnection);
            }
            if (cb) {
                cb(result);
            }
        };

        Async::TaskHandle handle = Async::AsyncTaskRunner::runSystemTask<MaterialSourceScanResultDTO>(
            QStringLiteral("Scan Material Sources"),
            self.get(),
            std::move(worker),
            std::move(completionCallback),
            QThreadPool::globalInstance());

        launchGuard.dismiss();

        if (handle.isValid()) {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_isScanningSources.load(std::memory_order_acquire)) {
                m_activeSourceScanHandle = handle;
            }
        }
        return handle;
    } catch (const std::exception& ex) {
        if (callback) {
            callback(Core::Result<MaterialSourceScanResultDTO>::failure(
                Core::Error::ErrorCode::OperationFailed,
                tr("Failed to start material source scan: %1").arg(QString::fromUtf8(ex.what()))));
        }
        return Async::TaskHandle{};
    } catch (...) {
        if (callback) {
            callback(Core::Result<MaterialSourceScanResultDTO>::failure(
                Core::Error::ErrorCode::Unknown,
                tr("Failed to start material source scan due to an unknown exception")));
        }
        return Async::TaskHandle{};
    }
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
