#pragma once

#include <QObject>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>

#include "Application/Async/TaskHandle.h"
#include "Application/Model/ModelImportDTOs.h"
#include "Core/Result/Result.h"

namespace Application::Common {
class ImportPrerequisiteService;
}

namespace Application::Model {

/**
 * @brief Application service orchestrating native Source 1 to CS2 model import pipelines.
 *
 * Implements the Application layer contract:
 * - Delegates common environment preparation to Application::Common::ImportPrerequisiteService.
 * - Translates Application ModelImportRequest into Workflow ModelImportOptions.
 * - Bridges asynchronous execution to Worker threads via Application::Async::AsyncTaskRunner.
 * - Enforces single-task concurrency and delivers QObject signals on the object's owning thread.
 * - Returns Application::Async::TaskHandle for unified cooperative cancellation and tracking.
 */
class ModelImportService
    : public QObject
    , public std::enable_shared_from_this<ModelImportService> {
    Q_OBJECT

    // PassKey idiom: enforces that ModelImportService can only be constructed
    // through its static create() factory, guaranteeing std::shared_ptr management.
    struct PassKey {
        explicit PassKey() = default;
    };

public:
    using ImportCallback = std::function<void(const Core::Result<ModelImportResultDTO>&)>;
    using MapScanCallback = std::function<void(const Core::Result<MapModelScanResultDTO>&)>;

    /**
     * @brief Factory method: creates a new ModelImportService managed by std::shared_ptr.
     *
     * Single Ownership Guarantee:
     * This service strictly disallows Qt parent-child ownership (parent is always nullptr)
     * to eliminate dual-ownership hazards.
     */
    static std::shared_ptr<ModelImportService> create(
        std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService = nullptr);

    explicit ModelImportService(
        PassKey,
        std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService = nullptr);
    ~ModelImportService() override;

    /**
     * @brief Asynchronously imports and compiles Source 1 models via AsyncTaskRunner.
     * @return TaskHandle providing task status and cancellation. An invalid handle is returned
     *         (with the failure delivered through @p callback) when an import is already in
     *         progress or the service is not managed by std::shared_ptr.
     */
    [[nodiscard]] Async::TaskHandle importModelsAsync(
        const ModelImportRequest& request,
        ImportCallback callback);

    /**
     * @brief Asynchronously scans referenced models from .vmf/.bsp map files.
     * Runs as a system background task (invisible to workflow task tree).
     */
    [[nodiscard]] Async::TaskHandle scanMapModelsAsync(
        const MapModelScanRequest& request,
        MapScanCallback callback);

    /**
     * @brief Requests cancellation of the currently active model import operation.
     */
    void cancelCurrentImport();

    /**
     * @brief Requests cancellation of the currently active map model scan operation.
     */
    void cancelCurrentMapScan();

    /**
     * @brief Returns true if a model import operation is currently in progress.
     */
    bool isImporting() const noexcept;

    /**
     * @brief Returns true if a map model scan operation is currently in progress.
     */
    bool isScanningMap() const noexcept;

    /**
     * @brief Access or replace the common prerequisite service.
     */
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService() const;
    void setPrerequisiteService(std::shared_ptr<Common::ImportPrerequisiteService> service);

signals:
    void isImportingChanged(bool importing);
    void isScanningMapChanged(bool scanning);

private:
    std::shared_ptr<Common::ImportPrerequisiteService> m_prerequisiteService;
    mutable std::mutex m_mutex;
    Async::TaskHandle m_activeTaskHandle;
    Async::TaskHandle m_activeScanHandle;
    std::atomic<bool> m_isImporting{false};
    std::atomic<bool> m_isScanningMap{false};
};

} // namespace Application::Model
