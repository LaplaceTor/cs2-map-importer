#pragma once

#include <QObject>
#include <QString>
#include <memory>
#include <functional>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <cstdint>

#include "Application/Particle/ParticleImportDTOs.h"
#include "Application/Async/TaskHandle.h"
#include "Core/Async/CancellationToken.h"
#include "Core/Result/Result.h"

namespace Application::Common {
class ImportPrerequisiteService;
}

namespace Application::Particle {

/**
 * @brief Application service orchestrating particle import and compilation pipelines.
 *
 * Implements the Application layer contract:
 * - Delegates common environment preparation to Application::Common::ImportPrerequisiteService.
 * - Translates UI/Application ParticleImportRequest into Workflow ParticleImportOptions.
 * - Wraps synchronous execution boundaries with Core::Error::ExecutionGuard.
 * - Bridges asynchronous execution to Worker threads via Application::Async::AsyncTaskRunner.
 * - Manages dual-plane lifecycle: TaskState in LogManager vs typed Result<ParticleImportResult>.
 * - Returns Application::Async::TaskHandle for unified cooperative cancellation and tracking.
 */
class ParticleImportService : public QObject, public std::enable_shared_from_this<ParticleImportService> {
    Q_OBJECT

    // PassKey idiom: enforces that ParticleImportService can only be constructed
    // through its static create() factory, guaranteeing std::shared_ptr management.
    struct PassKey {
        explicit PassKey() = default;
    };

public:
    using WorkflowRunner = std::function<Core::Result<ParticleImportResult>(
        const ParticleImportRequest&,
        const Core::Async::CancellationToken&)>;
    using MapScanCallback = std::function<void(const Core::Result<MapParticleScanResultDTO>&)>;

    /**
     * @brief Factory method: creates a new ParticleImportService managed by std::shared_ptr.
     *
     * Asynchronous execution and std::enable_shared_from_this require that instances
     * are strictly managed by std::shared_ptr. Direct stack allocation, raw new, or
     * std::make_unique are disallowed by constructor constraints.
     *
     * Single Ownership Guarantee:
     * This service strictly disallows Qt parent-child ownership (parent is always nullptr)
     * to eliminate dual-ownership hazards (double deletion or premature parent destruction).
     */
    static std::shared_ptr<ParticleImportService> create(
        std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService = nullptr);

    explicit ParticleImportService(
        PassKey,
        std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService = nullptr);
    ~ParticleImportService() override;

    /**
     * @brief Asynchronously imports particles using AsyncTaskRunner.
     * @return TaskHandle providing task status and cancellation. An invalid handle
     *         is returned (with the failure delivered through @p callback) when an
     *         import is already in progress.
     */
    Async::TaskHandle importParticlesAsync(
        const ParticleImportRequest& request,
        std::function<void(const Core::Result<ParticleImportResult>&)> callback);

    /**
     * @brief Asynchronously scans selected Source 1 BSP map files for particle manifests
     *        (*_particles.txt) and embedded .pcf files using a system background task.
     */
    [[nodiscard]] Async::TaskHandle scanMapParticlesAsync(
        const MapParticleScanRequest& request,
        MapScanCallback callback);

    /**
     * @brief Requests cancellation of the currently active import operation.
     */
    void cancelCurrentImport();

    /**
     * @brief Requests cancellation of the currently active BSP particle map scan.
     */
    void cancelCurrentMapScan();

    /**
     * @brief Returns true if an import operation is currently in progress.
     */
    bool isImporting() const;

    /**
     * @brief Returns true if a BSP map particle scan is currently in progress.
     */
    bool isScanningMap() const noexcept;

    /**
     * @brief Injects a custom workflow runner for testing.
     */
    void setWorkflowRunner(WorkflowRunner runner);

    /**
     * @brief Access the common prerequisite service.
     */
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService() const;
    void setPrerequisiteService(std::shared_ptr<Common::ImportPrerequisiteService> service);

signals:
    void isImportingChanged(bool isImporting);
    void isScanningMapChanged(bool isScanningMap);

private:
    Core::Result<ParticleImportResult> executeImport(
        const ParticleImportRequest& request,
        const Core::Async::CancellationToken& token = {});

    std::shared_ptr<Common::ImportPrerequisiteService> m_prerequisiteService;
    WorkflowRunner m_workflowRunner;
    mutable std::mutex m_mutex;
    Async::TaskHandle m_activeTaskHandle;
    Async::TaskHandle m_activeScanHandle;
    std::atomic<int> m_activeImportsCount{0};
    std::atomic<bool> m_isScanningMap{false};
};

} // namespace Application::Particle
