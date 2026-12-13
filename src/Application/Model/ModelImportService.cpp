#include "Application/Model/ModelImportService.h"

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
#include "Domain/Model/ModelConvertConfig.h"
#include "Domain/Model/Source1ModelParser.h"
#include "Workflow/Common/ImportContext.h"
#include "Workflow/Model/ModelImportOptions.h"
#include "Workflow/Model/ModelImportWorkflow.h"

namespace Application::Model {

namespace {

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

bool isRelativeModelEntry(const QString& rawItem, QString& outNormalized)
{
    const QString trimmed = rawItem.trimmed();
    if (trimmed.isEmpty() || trimmed.contains(u':') || QDir::isAbsolutePath(trimmed)) {
        return false;
    }
    QString slashNorm = trimmed;
    slashNorm.replace(u'\\', u'/');
    while (slashNorm.startsWith(u'/')) {
        slashNorm.remove(0, 1);
    }
    while (slashNorm.contains(QStringLiteral("//"))) {
        slashNorm.replace(QStringLiteral("//"), QStringLiteral("/"));
    }
    const QString lower = slashNorm.toLower();
    if (lower.startsWith(QStringLiteral("models/")) && lower.endsWith(QStringLiteral(".mdl"))) {
        outNormalized = lower;
        return true;
    }
    return false;
}

QStringList cleanModelInputList(const QStringList& rawItems)
{
    QStringList cleaned;
    QSet<QString> seen;
    cleaned.reserve(rawItems.size());
    for (const QString& item : rawItems) {
        QString relNorm;
        if (isRelativeModelEntry(item, relNorm)) {
            if (!seen.contains(relNorm)) {
                seen.insert(relNorm);
                cleaned.append(relNorm);
            }
            continue;
        }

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

ModelImportRequest sanitizeRequest(const ModelImportRequest& request)
{
    ModelImportRequest cleaned = request;
    cleaned.source1GameDir = Environment::GameEnvironmentService::cleanPath(request.source1GameDir);
    cleaned.cs2BaseDir = Environment::GameEnvironmentService::cleanPath(request.cs2BaseDir);
    cleaned.s1GameInfoDir = Environment::GameEnvironmentService::cleanPath(request.s1GameInfoDir);
    cleaned.addonName = request.addonName.trimmed();
    cleaned.gameId = request.gameId.trimmed();
    cleaned.sourceModelPaths = cleanModelInputList(request.sourceModelPaths);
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

Domain::Model::CharacterRigMode toCharacterRigMode(int modeValue) noexcept
{
    switch (modeValue) {
    case 1:
        return Domain::Model::CharacterRigMode::ConstraintDrive;
    case 2:
        return Domain::Model::CharacterRigMode::DirectRebind;
    default:
        return Domain::Model::CharacterRigMode::Off;
    }
}

QString probeLooseMdlCanonicalPath(const QString& absPath)
{
    Core::Error::ExecutionContext readCtx{
        .stage = QStringLiteral("Probing canonical model path from MDL header"),
        .resourcePath = absPath
    };
    auto bytesRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<QByteArray> {
        return Core::Result<QByteArray>::success(Core::FileSystem::FileSystem::readAll(absPath));
    }, readCtx);
    if (!bytesRes.isSuccess() || bytesRes.value().isEmpty()) {
        return {};
    }

    auto probeRes = Domain::Model::Source1ModelParser::probeCanonicalModelPath(bytesRes.value());
    if (!probeRes.isSuccess()) {
        return {};
    }

    QString canonical = probeRes.value().trimmed();
    canonical.replace(u'\\', u'/');
    while (canonical.startsWith(u'/')) {
        canonical.remove(0, 1);
    }
    while (canonical.contains(QStringLiteral("//"))) {
        canonical.replace(QStringLiteral("//"), QStringLiteral("/"));
    }
    canonical = canonical.toLower();
    if (canonical.isEmpty() || canonical.contains(u':') || canonical.contains(QStringLiteral(".."))) {
        return {};
    }
    if (!canonical.startsWith(QStringLiteral("models/"))) {
        canonical.prepend(QStringLiteral("models/"));
    }
    if (!canonical.endsWith(QStringLiteral(".mdl"))) {
        canonical.append(QStringLiteral(".mdl"));
    }
    if (canonical == QStringLiteral("models/.mdl") || canonical.endsWith(QStringLiteral("/.mdl"))) {
        return {};
    }
    return canonical;
}

void resolveModelInputs(
    const QStringList& sourceModelPaths,
    Workflow::Model::ModelImportOptions& options,
    const Workflow::Common::ImportContext& context)
{
    if (sourceModelPaths.isEmpty()) {
        return;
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

    QSet<QString> seenModelRelPaths;
    for (const QString& existing : options.modelRelativePaths) {
        seenModelRelPaths.insert(existing.trimmed().toLower());
    }

    auto registerLocalRoot = [&](const QString& candidateRoot) {
        const QString normalizedRoot = normalizeSearchRoot(candidateRoot);
        const QString rootKey = normalizedRoot.toLower();
        if (normalizedRoot.isEmpty() || knownS1DirRoots.contains(rootKey) || seenLocalRoots.contains(rootKey)) {
            return;
        }
        seenLocalRoots.insert(rootKey);
        options.localSearchRoots.emplace_back(normalizedRoot);
        context.info(ModelImportService::tr("Using local Source 1 model search root: %1").arg(normalizedRoot));
    };

    QStringList expandedLocalMdls;
    QSet<QString> seenLocalFiles;
    auto pushLocalMdl = [&](const QString& filePath) {
        const QString cleaned = QDir::cleanPath(filePath);
        const QString lower = cleaned.toLower();
        if (!seenLocalFiles.contains(lower) && lower.endsWith(QStringLiteral(".mdl"))) {
            seenLocalFiles.insert(lower);
            expandedLocalMdls.append(cleaned);
        }
    };

    for (const QString& rawItem : sourceModelPaths) {
        QString relNorm;
        if (isRelativeModelEntry(rawItem, relNorm)) {
            if (!seenModelRelPaths.contains(relNorm)) {
                seenModelRelPaths.insert(relNorm);
                options.modelRelativePaths.append(relNorm);
            }
            continue;
        }

        const QFileInfo fi(rawItem);
        if (!fi.exists()) {
            context.warning(ModelImportService::tr("Source model path does not exist: %1").arg(rawItem));
            continue;
        }
        if (fi.isDir()) {
            QStringList dirMatches;
            QDirIterator it(fi.absoluteFilePath(), QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString f = it.next();
                if (f.endsWith(QStringLiteral(".mdl"), Qt::CaseInsensitive)) {
                    dirMatches.append(f);
                }
            }
            dirMatches.sort(Qt::CaseInsensitive);
            for (const QString& f : dirMatches) {
                pushLocalMdl(f);
            }
        } else if (fi.isFile()) {
            if (!fi.fileName().endsWith(QStringLiteral(".mdl"), Qt::CaseInsensitive)) {
                context.warning(ModelImportService::tr("Ignoring unsupported source file: %1").arg(rawItem));
                continue;
            }
            pushLocalMdl(fi.absoluteFilePath());
        }
    }

    for (const QString& absPath : expandedLocalMdls) {
        QString slashPath = absPath;
        slashPath.replace(u'\\', u'/');
        const QStringList parts = slashPath.split(u'/', Qt::KeepEmptyParts);

        QVector<int> modelsIndices;
        for (int i = 1; i <= parts.size() - 2; ++i) {
            if (parts.at(i).compare(QStringLiteral("models"), Qt::CaseInsensitive) == 0) {
                modelsIndices.append(i);
            }
        }

        if (!modelsIndices.isEmpty()) {
            int primaryIdx = modelsIndices.last();
            for (const int idx : modelsIndices) {
                const QString candidateKey = normalizeSearchRoot(parts.mid(0, idx).join(u'/')).toLower();
                if (knownS1DirRoots.contains(candidateKey)) {
                    primaryIdx = idx;
                    break;
                }
            }

            registerLocalRoot(parts.mid(0, primaryIdx).join(u'/'));
            for (int k = modelsIndices.size() - 1; k >= 0; --k) {
                const int idx = modelsIndices.at(k);
                if (idx != primaryIdx) {
                    registerLocalRoot(parts.mid(0, idx).join(u'/'));
                }
            }

            const QString relPath = parts.mid(primaryIdx).join(u'/').toLower();
            if (!options.directModelOverrides.contains(relPath)) {
                options.directModelOverrides.insert(relPath, Core::Path::FilesystemPath(absPath));
            }
            if (!seenModelRelPaths.contains(relPath)) {
                seenModelRelPaths.insert(relPath);
                options.modelRelativePaths.append(relPath);
            }
        } else {
            // Loose .mdl outside any "models/" directory hierarchy:
            // probe studiohdr_t.name to restore canonical relative path, and register its parent dir
            // in localSearchRoots so sibling .vvd / .dx90.vtx / .phy / .ani files are discovered.
            const QFileInfo fi(absPath);
            const QString parentDir = normalizeSearchRoot(fi.absolutePath());
            registerLocalRoot(parentDir);

            QString relPath = probeLooseMdlCanonicalPath(absPath);
            if (relPath.isEmpty()) {
                const QString lowerName = fi.fileName().toLower();
                relPath = QStringLiteral("models/%1").arg(lowerName);
                if (options.directModelOverrides.contains(relPath)
                    && options.directModelOverrides.value(relPath).toString().compare(absPath, Qt::CaseInsensitive) != 0) {
                    int suffix = 1;
                    while (options.directModelOverrides.contains(relPath)) {
                        relPath = QStringLiteral("models/%1_%2.mdl")
                                      .arg(fi.completeBaseName().toLower())
                                      .arg(suffix++);
                    }
                }
            } else {
                context.info(ModelImportService::tr("Restored canonical path '%1' for loose MDL '%2'")
                                 .arg(relPath, fi.fileName()));
            }

            if (!options.directModelOverrides.contains(relPath)) {
                options.directModelOverrides.insert(relPath, Core::Path::FilesystemPath(absPath));
            }
            if (!seenModelRelPaths.contains(relPath)) {
                seenModelRelPaths.insert(relPath);
                options.modelRelativePaths.append(relPath);
            }
        }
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

ModelImportResultDTO toApplicationResult(const Workflow::Model::ModelImportResult& wfResult)
{
    ModelImportResultDTO dto;
    dto.totalRequested = wfResult.totalRequested;
    dto.convertedModels = wfResult.convertedModels;
    dto.skippedNative = wfResult.skippedNative;
    dto.failedModels = wfResult.failedModels;
    dto.convertedMaterials = wfResult.convertedMaterials;
    dto.skippedNativeMaterials = wfResult.skippedNativeMaterials;
    dto.compiledCount = wfResult.compiledCount;
    dto.generatedVmdlFiles = wfResult.generatedVmdlFiles;
    dto.generatedFbxFiles = wfResult.generatedFbxFiles;
    dto.compiledAssetPaths = wfResult.compiledAssetPaths;
    dto.warnings = wfResult.warnings;
    dto.errors = wfResult.errors;
    return dto;
}

Core::Result<ModelImportResultDTO> executeImportInternal(
    const std::shared_ptr<Common::ImportPrerequisiteService>& prereqService,
    const ModelImportRequest& request,
    const Workflow::Common::ImportContext& context)
{
    if (!prereqService) {
        return Core::Result<ModelImportResultDTO>::failure(
            Core::Error::ErrorCode::InvalidState,
            ModelImportService::tr("Prerequisite service is unavailable"));
    }

    auto prereqResult = prereqService->prepare(request, context, /*requireSource1=*/true);
    if (!prereqResult.isSuccess()) {
        if (prereqResult.isCancelled()) {
            return Core::Result<ModelImportResultDTO>::cancelled(prereqResult.message());
        }
        if (prereqResult.isSkipped()) {
            return Core::Result<ModelImportResultDTO>::skipped(prereqResult.message());
        }
        return Core::Result<ModelImportResultDTO>::failure(prereqResult.error(), prereqResult.message());
    }

    const auto& base = prereqResult.value();
    const Core::Path::FilesystemPath cs2BasePath(base.cs2BaseDir);
    const Core::Path::FilesystemPath addonsRoot = cs2BasePath / QStringLiteral("content/csgo_addons");
    const auto resolvedContentDir = addonsRoot.resolveBelow(base.addonName);
    if (!resolvedContentDir.has_value()) {
        return Core::Result<ModelImportResultDTO>::failure(
            Core::Error::ErrorCode::InvalidPath,
            ModelImportService::tr("Invalid target addon name: %1").arg(base.addonName));
    }

    Workflow::Model::ModelImportOptions options;
    if (!base.source1GameDir.isEmpty()) {
        options.searchTargets = resolveSearchTargets(base);
    }
    options.destContentDir = *resolvedContentDir;
    options.cs2BaseDir = cs2BasePath;
    options.vpkIndex = base.vpkIndex;
    options.cs2Index = base.cs2Index;
    options.archivePool = nullptr;

    for (const QString& packPath : request.extraPackArchives) {
        if (!packPath.isEmpty()) {
            options.extraPackArchives.emplace_back(packPath);
        }
    }

    options.convertConfig.importPhysics = request.importPhysics;
    options.convertConfig.importAnimations = request.importAnimations;
    options.convertConfig.importAllLods = request.importAllLods;
    options.convertConfig.highPrecisionTangentsAndUvs = request.highPrecisionTangentsAndUvs;
    options.convertConfig.preserveAllBones = true;
    options.convertConfig.characterRigMode = toCharacterRigMode(request.characterRigMode);

    options.overwriteNativeAssets = request.overwriteNativeAssets;
    options.skipModelMaterials = request.skipModelMaterials;
    options.compileResources = true;
    options.cleanupOnFailure = true;

    resolveModelInputs(request.sourceModelPaths, options, context);

    if (options.modelRelativePaths.isEmpty()) {
        return Core::Result<ModelImportResultDTO>::failure(
            Core::Error::ErrorCode::InvalidPath,
            ModelImportService::tr("No valid source MDL model files specified"));
    }

    context.info(ModelImportService::tr("Starting model import for addon '%1' (%2 model(s))")
                     .arg(base.addonName)
                     .arg(options.modelRelativePaths.size()));

    Workflow::Model::ModelImportWorkflow workflow;
    auto wfResult = workflow.execute(options, context);

    if (wfResult.isCancelled()) {
        context.info(ModelImportService::tr("Model import workflow was cancelled"));
        return Core::Result<ModelImportResultDTO>::cancelled(wfResult.message());
    }

    if (wfResult.isSkipped()) {
        context.info(ModelImportService::tr("Model import workflow was skipped: %1")
                         .arg(wfResult.message()));
        return Core::Result<ModelImportResultDTO>::skipped(wfResult.message());
    }

    if (wfResult.isSuccess()) {
        return Core::Result<ModelImportResultDTO>::success(
            toApplicationResult(wfResult.value()),
            wfResult.message());
    }

    if (wfResult.hasValue()) {
        return Core::Result<ModelImportResultDTO>::failure(
            wfResult.error(),
            wfResult.message(),
            toApplicationResult(wfResult.value()));
    }

    return Core::Result<ModelImportResultDTO>::failure(wfResult.error(), wfResult.message());
}

} // namespace

std::shared_ptr<ModelImportService> ModelImportService::create(
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService)
{
    return std::make_shared<ModelImportService>(PassKey{}, std::move(prerequisiteService));
}

ModelImportService::ModelImportService(
    PassKey,
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService)
    : QObject(nullptr)
    , m_prerequisiteService(prerequisiteService
          ? std::move(prerequisiteService)
          : std::make_shared<Common::ImportPrerequisiteService>(nullptr, Package::VpkIndexService::create()))
{
}

ModelImportService::~ModelImportService()
{
    cancelCurrentImport();
    cancelCurrentMapScan();
}

Async::TaskHandle ModelImportService::importModelsAsync(
    const ModelImportRequest& request,
    ImportCallback callback)
{
    // 1. Safe shared ownership check BEFORE modifying any state:
    auto self = weak_from_this().lock();
    if (!self) {
        if (callback) {
            callback(Core::Result<ModelImportResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("ModelImportService instance must be managed by std::shared_ptr to start async operations")));
        }
        return Async::TaskHandle{};
    }

    // 2. Reject overlapping imports atomically:
    bool expected = false;
    if (!m_isImporting.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        if (callback) {
            callback(Core::Result<ModelImportResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("Another model import operation is already in progress")));
        }
        return Async::TaskHandle{};
    }

    QMetaObject::invokeMethod(
        self.get(),
        [self]() { emit self->isImportingChanged(true); },
        Qt::QueuedConnection);

    // RAII scope guard rolls back state and notifies on QObject thread if dispatch throws.
    auto launchGuard = qScopeGuard([self]() {
        if (self->m_isImporting.exchange(false, std::memory_order_acq_rel)) {
            {
                std::lock_guard<std::mutex> lock(self->m_mutex);
                self->m_activeTaskHandle = Async::TaskHandle{};
            }
            QMetaObject::invokeMethod(
                self.get(),
                [self]() { emit self->isImportingChanged(false); },
                Qt::QueuedConnection);
        }
    });

    try {
        const ModelImportRequest cleanedRequest = sanitizeRequest(request);
        const int totalItems = cleanedRequest.sourceModelPaths.size();

        QString logBaseName = QStringLiteral("models_batch");
        QString taskName;
        if (totalItems == 1) {
            const QString singleItem = cleanedRequest.sourceModelPaths.first();
            const QFileInfo fi(singleItem);
            const QString displayName = fi.fileName().isEmpty() ? singleItem : fi.fileName();
            if (!fi.completeBaseName().isEmpty()) {
                logBaseName = fi.completeBaseName();
            }
            taskName = tr("Import Model: %1").arg(displayName);
        } else {
            taskName = tr("Import Models (%1 items)").arg(totalItems);
        }

        auto worker = [self, cleanedRequest](
                          std::shared_ptr<Core::Logging::TaskLoggingContext> taskCtx,
                          Core::Async::CancellationToken token) -> Core::Result<ModelImportResultDTO> {
            Workflow::Common::ImportContext ctx(taskCtx.get(), std::move(token));
            std::shared_ptr<Common::ImportPrerequisiteService> prereq;
            {
                std::lock_guard<std::mutex> lock(self->m_mutex);
                prereq = self->m_prerequisiteService;
            }
            return executeImportInternal(prereq, cleanedRequest, ctx);
        };

        auto completionCallback = [self, cb = std::move(callback)](
                                      const Core::Result<ModelImportResultDTO>& result) {
            if (self->m_isImporting.exchange(false, std::memory_order_acq_rel)) {
                {
                    std::lock_guard<std::mutex> lock(self->m_mutex);
                    self->m_activeTaskHandle = Async::TaskHandle{};
                }
                QMetaObject::invokeMethod(
                    self.get(),
                    [self]() { emit self->isImportingChanged(false); },
                    Qt::QueuedConnection);
            }
            if (cb) {
                cb(result);
            }
        };

        Async::TaskHandle handle = Async::AsyncTaskRunner::runWorkflowTask<ModelImportResultDTO>(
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
            if (m_isImporting.load(std::memory_order_acquire)) {
                m_activeTaskHandle = handle;
            }
        }

        return handle;
    } catch (const std::exception& ex) {
        if (callback) {
            callback(Core::Result<ModelImportResultDTO>::failure(
                Core::Error::ErrorCode::OperationFailed,
                tr("Failed to start async model import task: %1").arg(QString::fromUtf8(ex.what()))));
        }
        return Async::TaskHandle{};
    } catch (...) {
        if (callback) {
            callback(Core::Result<ModelImportResultDTO>::failure(
                Core::Error::ErrorCode::Unknown,
                tr("Failed to start async model import task due to an unknown exception")));
        }
        return Async::TaskHandle{};
    }
}

void ModelImportService::cancelCurrentImport()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_activeTaskHandle.isValid()) {
        m_activeTaskHandle.cancel();
    }
}

void ModelImportService::cancelCurrentMapScan()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_activeScanHandle.isValid()) {
        m_activeScanHandle.cancel();
    }
}

bool ModelImportService::isImporting() const noexcept
{
    return m_isImporting.load(std::memory_order_acquire);
}

bool ModelImportService::isScanningMap() const noexcept
{
    return m_isScanningMap.load(std::memory_order_acquire);
}

Async::TaskHandle ModelImportService::scanMapModelsAsync(
    const MapModelScanRequest& request,
    MapScanCallback callback)
{
    auto self = weak_from_this().lock();
    if (!self) {
        if (callback) {
            callback(Core::Result<MapModelScanResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("ModelImportService instance must be managed by std::shared_ptr to start async operations")));
        }
        return Async::TaskHandle{};
    }

    bool expected = false;
    if (!m_isScanningMap.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        if (callback) {
            callback(Core::Result<MapModelScanResultDTO>::failure(
                Core::Error::ErrorCode::InvalidState,
                tr("Another map model scan is already in progress")));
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
        MapModelScanRequest cleaned;
        cleaned.mapPaths = cleanLocalPathList(request.mapPaths);
        cleaned.source1GameDir = Environment::GameEnvironmentService::cleanPath(request.source1GameDir);
        cleaned.s1GameInfoDir = Environment::GameEnvironmentService::cleanPath(request.s1GameInfoDir);

        auto worker = [cleaned](
                          const Async::SystemTaskLog& sysLog,
                          Core::Async::CancellationToken token) -> Core::Result<MapModelScanResultDTO> {
            if (cleaned.mapPaths.isEmpty()) {
                return Core::Result<MapModelScanResultDTO>::failure(
                    Core::Error::ErrorCode::InvalidArgument,
                    tr("No map files were specified"));
            }

            Domain::Map::MapModelScanOptions scanOpts;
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

            MapModelScanResultDTO dto;
            QSet<QString> seenModels;
            QSet<QString> seenPacks;
            QString firstErrorMsg;
            Core::Error::Error firstError;

            for (const QString& mapPath : cleaned.mapPaths) {
                if (token.isCancelled()) {
                    return Core::Result<MapModelScanResultDTO>::cancelled(
                        tr("Map model scan was cancelled"));
                }

                auto scanRes = Domain::Map::MapAssetScanner::scanModels(
                    Core::Path::FilesystemPath(mapPath),
                    scanOpts);
                if (scanRes.isCancelled()) {
                    return Core::Result<MapModelScanResultDTO>::cancelled(scanRes.message());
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
                for (const QString& mdl : single.modelRelativePaths) {
                    if (!seenModels.contains(mdl)) {
                        seenModels.insert(mdl);
                        dto.modelRelativePaths.append(mdl);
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
                return Core::Result<MapModelScanResultDTO>::failure(
                    firstError.isSuccess() ? Core::Error::Error(Core::Error::ErrorCode::OperationFailed, firstErrorMsg) : firstError,
                    firstErrorMsg.isEmpty() ? tr("Failed to scan selected map files") : firstErrorMsg);
            }

            sysLog.info(QStringLiteral("Scanned %1 map(s): %2 model(s), %3 BSP pack(s)")
                .arg(dto.scannedMapCount)
                .arg(dto.modelRelativePaths.size())
                .arg(dto.extraPackArchives.size()));

            return Core::Result<MapModelScanResultDTO>::success(std::move(dto));
        };

        auto completionCallback = [self, cb = std::move(callback)](
                                      const Core::Result<MapModelScanResultDTO>& result) {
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

        Async::TaskHandle handle = Async::AsyncTaskRunner::runSystemTask<MapModelScanResultDTO>(
            QStringLiteral("Scan Map Models"),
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
            callback(Core::Result<MapModelScanResultDTO>::failure(
                Core::Error::ErrorCode::OperationFailed,
                tr("Failed to start map model scan: %1").arg(QString::fromUtf8(ex.what()))));
        }
        return Async::TaskHandle{};
    } catch (...) {
        if (callback) {
            callback(Core::Result<MapModelScanResultDTO>::failure(
                Core::Error::ErrorCode::Unknown,
                tr("Failed to start map model scan due to an unknown exception")));
        }
        return Async::TaskHandle{};
    }
}

std::shared_ptr<Common::ImportPrerequisiteService> ModelImportService::prerequisiteService() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_prerequisiteService;
}

void ModelImportService::setPrerequisiteService(
    std::shared_ptr<Common::ImportPrerequisiteService> service)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_prerequisiteService = service
        ? std::move(service)
        : std::make_shared<Common::ImportPrerequisiteService>();
}

} // namespace Application::Model
