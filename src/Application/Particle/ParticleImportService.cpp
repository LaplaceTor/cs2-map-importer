#include <QCoreApplication>
#include "Application/Particle/ParticleImportService.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QScopeGuard>
#include <QSet>

#include "Core/Error/ExecutionGuard.h"
#include "Application/Async/AsyncTaskRunner.h"
#include "Application/Common/ImportPrerequisiteService.h"
#include "Application/Common/Internal/ImportServiceHelpers.h"
#include "Application/Environment/GameEnvironmentService.h"
#include "Application/Package/VpkIndexService.h"
#include "Domain/Asset/AssetPath.h"
#include "Domain/Map/MapAssetScanner.h"
#include "Workflow/Particle/ParticleImportWorkflow.h"
#include "Workflow/Particle/ParticleImportOptions.h"
#include "Workflow/Common/ImportContext.h"
#include "Core/Logging/TaskLoggingContext.h"
#include "Core/Error/ErrorCode.h"

namespace Application::Particle {

namespace {

using Common::Internal::cleanLocalPathList;
using Common::Internal::resolveSearchTargets;
using Common::Internal::runMapBatchScan;

bool isRelativePcfEntry(const QString& raw, QString& outNormalized)
{
    const QString trimmed = raw.trimmed();
    if (trimmed.isEmpty() || trimmed.startsWith(QLatin1String("//")) || trimmed.startsWith(QLatin1String("\\\\"))
        || QFileInfo(trimmed).isAbsolute() || !trimmed.endsWith(QLatin1String(".pcf"), Qt::CaseInsensitive)) {
        return false;
    }
    const QString normalized = Domain::Asset::AssetPath::normalizeAssetRelativePath(trimmed, u"particles/", u".pcf");
    if (normalized.isEmpty()) {
        return false;
    }
    outNormalized = normalized;
    return true;
}

Workflow::Particle::ParticleImportOptions toWorkflowOptions(
    const ParticleImportRequest& request,
    const Common::ValidatedBaseImport& base,
    const std::vector<Core::Path::FilesystemPath>& pcfPaths,
    const QStringList& relativePcfPaths)
{
    Workflow::Particle::ParticleImportOptions options;
    options.source1GameDir = Core::Path::FilesystemPath(base.source1GameDir);
    options.s1GameInfoDir = Core::Path::FilesystemPath(base.s1GameInfoDir);
    options.cs2BaseDir = Core::Path::FilesystemPath(base.cs2BaseDir);
    options.addonName = base.addonName;
    options.destContentDir = base.destContentDir;
    if (!base.source1GameDir.isEmpty()) {
        options.searchTargets = resolveSearchTargets(base);
    }
    options.sourcePcfPaths = pcfPaths;
    options.pcfRelativePaths = relativePcfPaths;
    options.allowDepthBlend = request.allowDepthBlend;
    options.disableDiffuse = request.disableDiffuse;
    options.resourceCompilerExe = base.resourceCompilerExe;
    options.vpkIndex = base.vpkIndex;
    options.cs2Index = base.cs2Index;

    QSet<QString> seenPacks;
    QSet<QString> seenLocalRoots;
    for (const QString& rawPack : request.extraPackArchives) {
        const QString cleaned = Environment::GameEnvironmentService::cleanPath(rawPack);
        if (cleaned.isEmpty() || !QFile::exists(cleaned)) {
            continue;
        }
        const QString packKey = QDir::cleanPath(cleaned).toLower();
        if (!seenPacks.contains(packKey)) {
            seenPacks.insert(packKey);
            options.extraPackArchives.emplace_back(cleaned);
        }
        // If a BSP lives in <mod>/maps/<name>.bsp, add <mod> as a local search root for loose companions
        const QFileInfo fi(cleaned);
        const QDir parentDir = fi.dir();
        if (parentDir.dirName().compare(QStringLiteral("maps"), Qt::CaseInsensitive) == 0) {
            QDir modDir = parentDir;
            if (modDir.cdUp()) {
                const QString modRoot = QDir::cleanPath(modDir.absolutePath());
                const QString modKey = modRoot.toLower();
                if (!modRoot.isEmpty() && !seenLocalRoots.contains(modKey)) {
                    seenLocalRoots.insert(modKey);
                    options.localSearchRoots.emplace_back(modRoot);
                }
            }
        }
    }
    return options;
}

ParticleImportResult toApplicationResult(const Workflow::Particle::ParticleImportWorkflowResult& wfVal)
{
    ParticleImportResult appResult;
    appResult.succeeded = (wfVal.totalCompiled > 0);
    appResult.generatedVpcfFiles = wfVal.generatedVpcfFiles;
    appResult.compiledVpcfCFiles = wfVal.compiledVpcfCFiles;
    appResult.failedPcfFiles = wfVal.failedPcfFiles;
    appResult.totalConverted = wfVal.totalConverted;
    appResult.totalCompiled = wfVal.totalCompiled;
    appResult.totalFailed = wfVal.totalFailed;
    appResult.totalTexturesExported = wfVal.totalTexturesExported;
    appResult.totalTexturesReusedCs2 = wfVal.totalTexturesReusedCs2;
    appResult.totalModelsConverted = wfVal.totalModelsConverted;
    appResult.totalModelsReusedCs2 = wfVal.totalModelsReusedCs2;
    appResult.totalCascadedSystems = wfVal.totalCascadedSystems;
    return appResult;
}

Core::Result<ParticleImportResult> executeImportInternal(
    const std::shared_ptr<Common::ImportPrerequisiteService>& prereqService,
    const ParticleImportService::WorkflowRunner& customRunner,
    const ParticleImportRequest& request,
    const Workflow::Common::ImportContext& context)
{
    if (customRunner) {
        return customRunner(request, context.token());
    }

    // Step 1: Common prerequisite preparation (validation & lease acquisition)
    if (!prereqService) {
        return Core::Result<ParticleImportResult>::failure(
            Core::Error::ErrorCode::InvalidState,
            QCoreApplication::translate("ParticleImportService", "Prerequisite service is unavailable"));
    }

    auto prereqResult = prereqService->prepare(request, context);
    if (!prereqResult.isSuccess()) {
        return prereqResult.propagateNonSuccess<ParticleImportResult>();
    }

    const auto& base = prereqResult.value();

    // Step 2: Validate particle-specific request parameters (disk paths and/or BSP-scanned relative PCF paths)
    std::vector<Core::Path::FilesystemPath> validPcfPaths;
    QStringList relativePcfPaths;
    QSet<QString> seenRelPcfs;
    for (const QString& rawPath : request.sourcePcfPaths) {
        QString relNorm;
        if (isRelativePcfEntry(rawPath, relNorm)) {
            if (!seenRelPcfs.contains(relNorm)) {
                seenRelPcfs.insert(relNorm);
                relativePcfPaths.append(relNorm);
            }
            continue;
        }

        const QString cleaned = Environment::GameEnvironmentService::cleanPath(rawPath);
        if (!cleaned.isEmpty()) {
            if (QFile::exists(cleaned)) {
                validPcfPaths.emplace_back(cleaned);
            } else {
                context.warning(QCoreApplication::translate("ParticleImportService", "Source PCF file does not exist: %1")
                    .arg(cleaned));
            }
        }
    }

    const qsizetype totalPcfInputs =
        static_cast<qsizetype>(validPcfPaths.size()) + relativePcfPaths.size();
    if (totalPcfInputs == 0) {
        return Core::Result<ParticleImportResult>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("ParticleImportService", "No valid source PCF files specified"));
    }

    context.info(QCoreApplication::translate("ParticleImportService", "Starting particle import for addon '%1' with %2 PCF file(s)")
        .arg(base.addonName).arg(totalPcfInputs));

    // Step 3: Build Workflow Options & Invoke Workflow
    const auto options = toWorkflowOptions(request, base, validPcfPaths, relativePcfPaths);
    auto wfResult = Workflow::Particle::ParticleImportWorkflow::run(options, context);

    if (wfResult.isCancelled()) {
        context.info(QCoreApplication::translate("ParticleImportService", "Particle import workflow was cancelled"));
        return Core::Result<ParticleImportResult>::cancelled(wfResult.message());
    }

    if (wfResult.isSkipped()) {
        context.info(QCoreApplication::translate("ParticleImportService", "Particle import workflow was skipped: %1").arg(wfResult.message()));
        return Core::Result<ParticleImportResult>::skipped(wfResult.message());
    }

    // Step 4: Map Workflow Result to Application Result DTO
    const auto appResult = toApplicationResult(wfResult.valueOr(Workflow::Particle::ParticleImportWorkflowResult{}));

    if (appResult.totalCompiled > 0) {
        QString summaryMsg;
        if (appResult.totalFailed == 0) {
            summaryMsg = QCoreApplication::translate("ParticleImportService", "Successfully compiled %1 particle resource(s).")
                .arg(appResult.totalCompiled);
        } else {
            summaryMsg = QCoreApplication::translate("ParticleImportService", "%1 particle resource(s) succeeded, %2 failed.")
                .arg(appResult.totalCompiled).arg(appResult.totalFailed);
        }
        return Core::Result<ParticleImportResult>::success(appResult, summaryMsg);
    }

    // Failure when 0 resources compiled
    const QString failureMsg = wfResult.isFailure() && !wfResult.message().isEmpty()
        ? wfResult.message()
        : QCoreApplication::translate("ParticleImportService", "Particle import failed: No particle resources could be compiled.");
    context.error(failureMsg);
    return Core::Result<ParticleImportResult>::failure(
        wfResult.isFailure() ? wfResult.error() : Core::Error::Error(Core::Error::ErrorCode::OperationFailed, failureMsg),
        failureMsg,
        appResult);
}

} // namespace


std::shared_ptr<ParticleImportService> ParticleImportService::create(
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService)
{
    return std::make_shared<ParticleImportService>(PassKey{}, std::move(prerequisiteService));
}

ParticleImportService::ParticleImportService(
    PassKey,
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService)
    : QObject(nullptr)
    , m_prerequisiteService(prerequisiteService
          ? std::move(prerequisiteService)
          : std::make_shared<Common::ImportPrerequisiteService>(nullptr, Package::VpkIndexService::create()))
    , m_workflowRunner(nullptr)
{
}

ParticleImportService::~ParticleImportService()
{
    cancelCurrentImport();
    cancelCurrentMapScan();
}

Async::TaskHandle ParticleImportService::importParticlesAsync(
    const ParticleImportRequest& request,
    std::function<void(const Core::Result<ParticleImportResult>&)> callback)
{
    return m_importSlot.launch<ParticleImportResult>(
        this,
        QCoreApplication::translate("ParticleImportService", "ParticleImportService instance must be managed by std::shared_ptr to start async operations"),
        QCoreApplication::translate("ParticleImportService", "Another import operation is already in progress"),
        QCoreApplication::translate("ParticleImportService", "Failed to start async import task"),
        [](ParticleImportService& svc, bool busy) { emit svc.isImportingChanged(busy); },
        [request](const std::shared_ptr<ParticleImportService>& self, auto completionCallback) {
            QString pcfBaseName;
            QString taskName;
            if (request.sourcePcfPaths.size() == 1) {
                const QString p = Environment::GameEnvironmentService::cleanPath(request.sourcePcfPaths.first());
                const QString pcfFileName = p.isEmpty() ? QStringLiteral("PCF") : QFileInfo(p).fileName();
                pcfBaseName = p.isEmpty() ? QStringLiteral("pcf") : QFileInfo(p).completeBaseName();
                taskName = QCoreApplication::translate("ParticleImportService", "Import Particle: %1").arg(pcfFileName);
            } else {
                pcfBaseName = QStringLiteral("particles_batch");
                taskName = QCoreApplication::translate("ParticleImportService", "Import Particles (%1 files)")
                    .arg(request.sourcePcfPaths.size());
            }

            auto worker = [self, request](std::shared_ptr<Core::Logging::TaskLoggingContext> taskCtx,
                                          Core::Async::CancellationToken token) -> Core::Result<ParticleImportResult> {
                Workflow::Common::ImportContext ctx(taskCtx.get(), std::move(token));
                std::shared_ptr<Common::ImportPrerequisiteService> prereq;
                WorkflowRunner runner;
                {
                    std::lock_guard<std::mutex> lock(self->m_mutex);
                    prereq = self->m_prerequisiteService;
                    runner = self->m_workflowRunner;
                }
                return executeImportInternal(prereq, runner, request, ctx);
            };

            return Async::AsyncTaskRunner::runWorkflowTask<ParticleImportResult>(
                taskName,
                pcfBaseName,
                self.get(),
                std::move(worker),
                std::move(completionCallback),
                QThreadPool::globalInstance());
        },
        std::move(callback));
}

void ParticleImportService::cancelCurrentImport()
{
    m_importSlot.cancel();
}

void ParticleImportService::cancelCurrentMapScan()
{
    m_mapScanSlot.cancel();
}

bool ParticleImportService::isImporting() const
{
    return m_importSlot.isActive();
}

bool ParticleImportService::isScanningMap() const noexcept
{
    return m_mapScanSlot.isActive();
}

Async::TaskHandle ParticleImportService::scanMapParticlesAsync(
    const MapParticleScanRequest& request,
    MapScanCallback callback)
{
    return m_mapScanSlot.launch<MapParticleScanResultDTO>(
        this,
        QCoreApplication::translate("ParticleImportService", "ParticleImportService instance must be managed by std::shared_ptr to start async operations"),
        QCoreApplication::translate("ParticleImportService", "Another map particle scan is already in progress"),
        QCoreApplication::translate("ParticleImportService", "Failed to start map particle scan"),
        [](ParticleImportService& svc, bool busy) { emit svc.isScanningMapChanged(busy); },
        [request](const std::shared_ptr<ParticleImportService>& self, auto completionCallback) {
            const QStringList cleanedMapPaths = cleanLocalPathList(request.mapPaths);

            auto worker = [cleanedMapPaths](
                              const Async::SystemTaskLog& sysLog,
                              Core::Async::CancellationToken token) -> Core::Result<MapParticleScanResultDTO> {
                Domain::Map::MapParticleScanOptions scanOpts;
                scanOpts.token = token;

                QSet<QString> seenPcfs;
                auto res = runMapBatchScan<MapParticleScanResultDTO>(
                    cleanedMapPaths,
                    QCoreApplication::translate("ParticleImportService", "No BSP map files were specified"),
                    QCoreApplication::translate("ParticleImportService", "Map particle scan was cancelled"),
                    QCoreApplication::translate("ParticleImportService", "Failed to scan selected BSP map files"),
                    sysLog,
                    token,
                    [&](const Core::Path::FilesystemPath& mapPath) {
                        return Domain::Map::MapAssetScanner::scanBspParticles(mapPath, scanOpts);
                    },
                    [&](const Domain::Map::MapParticleScanResult& single, MapParticleScanResultDTO& dto) {
                        for (const QString& pcf : single.pcfRelativePaths) {
                            if (!seenPcfs.contains(pcf)) {
                                seenPcfs.insert(pcf);
                                dto.pcfRelativePaths.append(pcf);
                            }
                        }
                    });
                if (res.isSuccess()) {
                    const auto& dto = res.value();
                    sysLog.info(QStringLiteral("Scanned %1 BSP map(s): %2 PCF(s), %3 BSP pack(s)")
                        .arg(dto.scannedMapCount)
                        .arg(dto.pcfRelativePaths.size())
                        .arg(dto.extraPackArchives.size()));
                }
                return res;
            };

            return Async::AsyncTaskRunner::runSystemTask<MapParticleScanResultDTO>(
                QStringLiteral("Scan Map Particles"),
                self.get(),
                std::move(worker),
                std::move(completionCallback),
                QThreadPool::globalInstance());
        },
        std::move(callback));
}

void ParticleImportService::setWorkflowRunner(WorkflowRunner runner)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_workflowRunner = std::move(runner);
}

std::shared_ptr<Common::ImportPrerequisiteService> ParticleImportService::prerequisiteService() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_prerequisiteService;
}

void ParticleImportService::setPrerequisiteService(
    std::shared_ptr<Common::ImportPrerequisiteService> service)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_prerequisiteService = service
        ? std::move(service)
        : std::make_shared<Common::ImportPrerequisiteService>();
}

Core::Result<ParticleImportResult> ParticleImportService::executeImport(
    const ParticleImportRequest& request,
    const Core::Async::CancellationToken& token)
{
    return Core::Error::ExecutionGuard::guard<ParticleImportResult>([&]() {
        std::shared_ptr<Common::ImportPrerequisiteService> prereq;
        WorkflowRunner runner;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            prereq = m_prerequisiteService;
            runner = m_workflowRunner;
        }
        Workflow::Common::ImportContext context(nullptr, token);
        return executeImportInternal(prereq, runner, request, context);
    }, QCoreApplication::translate("ParticleImportService", "Particle import failed"));
}

} // namespace Application::Particle
