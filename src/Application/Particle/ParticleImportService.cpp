#include <QCoreApplication>
#include "Application/Particle/ParticleImportService.h"

#include <QScopeGuard>
#include <QFile>
#include <QFileInfo>

#include "Core/Error/ExecutionGuard.h"
#include "Application/Async/AsyncTaskRunner.h"
#include "Application/Common/ImportPrerequisiteService.h"
#include "Application/Environment/GameEnvironmentService.h"
#include "Application/Package/VpkIndexService.h"
#include "Workflow/Particle/ParticleImportWorkflow.h"
#include "Workflow/Particle/ParticleImportOptions.h"
#include "Workflow/Common/ImportContext.h"
#include "Core/Logging/TaskLoggingContext.h"
#include "Core/Error/ErrorCode.h"

namespace Application::Particle {

namespace {

Workflow::Particle::ParticleImportOptions toWorkflowOptions(
    const ParticleImportRequest& request,
    const Common::ValidatedBaseImport& base,
    const std::vector<Core::Path::FilesystemPath>& pcfPaths)
{
    Workflow::Particle::ParticleImportOptions options;
    options.source1GameDir = Core::Path::FilesystemPath(base.source1GameDir);
    options.s1GameInfoDir = Core::Path::FilesystemPath(base.s1GameInfoDir);
    options.cs2BaseDir = Core::Path::FilesystemPath(base.cs2BaseDir);
    options.addonName = base.addonName;
    options.sourcePcfPaths = pcfPaths;
    options.allowDepthBlend = request.allowDepthBlend;
    options.disableDiffuse = request.disableDiffuse;
    options.resourceCompilerExe = base.resourceCompilerExe;
    options.vpkIndex = base.vpkIndex;
    options.cs2Index = base.cs2Index;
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
        if (prereqResult.isCancelled()) {
            return Core::Result<ParticleImportResult>::cancelled(prereqResult.message());
        }
        if (prereqResult.isSkipped()) {
            return Core::Result<ParticleImportResult>::skipped(prereqResult.message());
        }
        return Core::Result<ParticleImportResult>::failure(prereqResult.error(), prereqResult.message());
    }

    const auto& base = prereqResult.value();

    // Step 2: Validate particle-specific request parameters
    std::vector<Core::Path::FilesystemPath> validPcfPaths;
    for (const QString& rawPath : request.sourcePcfPaths) {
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

    if (validPcfPaths.empty()) {
        return Core::Result<ParticleImportResult>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("ParticleImportService", "No valid source PCF files specified"));
    }

    context.info(QCoreApplication::translate("ParticleImportService", "Starting particle import for addon '%1' with %2 PCF file(s)")
        .arg(base.addonName).arg(validPcfPaths.size()));

    // Step 3: Build Workflow Options & Invoke Workflow
    const auto options = toWorkflowOptions(request, base, validPcfPaths);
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
}

Async::TaskHandle ParticleImportService::importParticlesAsync(
    const ParticleImportRequest& request,
    std::function<void(const Core::Result<ParticleImportResult>&)> callback)
{
    // 1. Safe shared ownership check BEFORE modifying any state or counters:
    // If the instance is not managed by std::shared_ptr, weak_from_this().lock()
    // returns nullptr without throwing std::bad_weak_ptr.
    auto self = weak_from_this().lock();
    if (!self) {
        if (callback) {
            callback(Core::Result<ParticleImportResult>::failure(
                Core::Error::ErrorCode::InvalidState,
                QCoreApplication::translate("ParticleImportService", "ParticleImportService instance must be managed by std::shared_ptr to start async operations")));
        }
        return Async::TaskHandle{};
    }

    // 2. Reject overlapping imports atomically: a second concurrent import would
    // overwrite m_activeTaskHandle and become uncancellable.
    if (m_activeImportsCount.fetch_add(1, std::memory_order_relaxed) != 0) {
        m_activeImportsCount.fetch_sub(1, std::memory_order_relaxed);
        if (callback) {
            callback(Core::Result<ParticleImportResult>::failure(
                Core::Error::ErrorCode::InvalidState,
                QCoreApplication::translate("ParticleImportService", "Another import operation is already in progress")));
        }
        return Async::TaskHandle{};
    }
    emit isImportingChanged(true);

    // RAII scope guard ensures m_activeImportsCount and isImportingChanged state roll back
    // if an exception is thrown before the task is successfully dispatched.
    auto launchGuard = qScopeGuard([&]() {
        if (m_activeImportsCount.fetch_sub(1, std::memory_order_relaxed) == 1) {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_activeTaskHandle = Async::TaskHandle{};
            }
            emit isImportingChanged(false);
        }
    });

    try {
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

        auto completionCallback = [self, cb = callback](const Core::Result<ParticleImportResult>& result) {
            if (self->m_activeImportsCount.fetch_sub(1, std::memory_order_relaxed) == 1) {
                {
                    std::lock_guard<std::mutex> lock(self->m_mutex);
                    self->m_activeTaskHandle = Async::TaskHandle{};
                }
                emit self->isImportingChanged(false);
            }
            if (cb) {
                cb(result);
            }
        };

        Async::TaskHandle handle = Async::AsyncTaskRunner::runWorkflowTask<ParticleImportResult>(
            taskName,
            pcfBaseName,
            self.get(),
            std::move(worker),
            std::move(completionCallback),
            QThreadPool::globalInstance());

        // Successfully dispatched into AsyncTaskRunner. AsyncTaskRunner now guarantees completionCallback
        // invocation (even if task context creation fails), so dismiss the launch guard.
        launchGuard.dismiss();

        if (handle.isValid()) {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_activeTaskHandle = handle;
        }

        return handle;
    } catch (const std::exception& ex) {
        // launchGuard automatically rolls back state upon unwinding
        if (callback) {
            callback(Core::Result<ParticleImportResult>::failure(
                Core::Error::ErrorCode::OperationFailed,
                QCoreApplication::translate("ParticleImportService", "Failed to start async import task: %1")
                    .arg(QString::fromUtf8(ex.what()))));
        }
        return Async::TaskHandle{};
    } catch (...) {
        // launchGuard automatically rolls back state upon unwinding
        if (callback) {
            callback(Core::Result<ParticleImportResult>::failure(
                Core::Error::ErrorCode::Unknown,
                QCoreApplication::translate("ParticleImportService", "Failed to start async import task due to an unknown exception")));
        }
        return Async::TaskHandle{};
    }
}

void ParticleImportService::cancelCurrentImport()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_activeTaskHandle.isValid()) {
        m_activeTaskHandle.cancel();
    }
}

bool ParticleImportService::isImporting() const
{
    return m_activeImportsCount.load(std::memory_order_relaxed) > 0;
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
