#pragma once

#include <QObject>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>

#include "Application/Async/TaskHandle.h"
#include "Application/Material/MaterialConvertDTOs.h"
#include "Core/Result/Result.h"

namespace Application::Common {
class ImportPrerequisiteService;
}

namespace Application::Material {

/**
 * @brief Application service orchestrating Source 1 to CS2 material conversion pipelines.
 *
 * Implements the Application layer contract:
 * - Delegates common environment preparation to Application::Common::ImportPrerequisiteService.
 * - Translates Application MaterialConvertRequest into Workflow MaterialConvertOptions.
 * - Bridges asynchronous execution to Worker threads via Application::Async::AsyncTaskRunner.
 * - Enforces single-task concurrency and delivers QObject signals on the object's owning thread.
 * - Returns Application::Async::TaskHandle for unified cooperative cancellation and tracking.
 */
class MaterialConvertService
    : public QObject
    , public std::enable_shared_from_this<MaterialConvertService> {
    Q_OBJECT

    // PassKey idiom: enforces that MaterialConvertService can only be constructed
    // through its static create() factory, guaranteeing std::shared_ptr management.
    struct PassKey {
        explicit PassKey() = default;
    };

public:
    using ConvertCallback = std::function<void(const Core::Result<MaterialConvertResultDTO>&)>;
    using MapScanCallback = std::function<void(const Core::Result<MapMaterialScanResultDTO>&)>;
    using SourceScanCallback = std::function<void(const Core::Result<MaterialSourceScanResultDTO>&)>;

    /**
     * @brief Factory method: creates a new MaterialConvertService managed by std::shared_ptr.
     *
     * Single Ownership Guarantee:
     * This service strictly disallows Qt parent-child ownership (parent is always nullptr)
     * to eliminate dual-ownership hazards.
     */
    static std::shared_ptr<MaterialConvertService> create(
        std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService = nullptr);

    explicit MaterialConvertService(
        PassKey,
        std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService = nullptr);
    ~MaterialConvertService() override;

    /**
     * @brief Asynchronously converts materials, explicit sprites, and skyboxes via AsyncTaskRunner.
     * @return TaskHandle providing task status and cancellation. An invalid handle is returned
     *         (with the failure delivered through @p callback) when a conversion is already in
     *         progress or the service is not managed by std::shared_ptr.
     */
    [[nodiscard]] Async::TaskHandle convertMaterialsAsync(
        const MaterialConvertRequest& request,
        ConvertCallback callback);

    /**
     * @brief Asynchronously scans referenced materials and skyboxes from .vmf/.bsp map files.
     * Runs as a system background task (invisible to workflow task tree).
     */
    [[nodiscard]] Async::TaskHandle scanMapMaterialsAsync(
        const MapMaterialScanRequest& request,
        MapScanCallback callback);

    /**
     * @brief Asynchronously expands and pre-filters local .vmt and legacy_import .vmat sources.
     * Runs as a system background task (invisible to workflow task tree).
     */
    [[nodiscard]] Async::TaskHandle scanMaterialSourcesAsync(
        const MaterialSourceScanRequest& request,
        SourceScanCallback callback);

    /**
     * @brief Requests cancellation of the currently active conversion operation.
     */
    void cancelCurrentConversion();

    /**
     * @brief Requests cancellation of the currently active map material scan operation.
     */
    void cancelCurrentMapScan();

    /**
     * @brief Requests cancellation of the currently active local material source scan operation.
     */
    void cancelCurrentSourceScan();

    /**
     * @brief Returns true if a material conversion operation is currently in progress.
     */
    bool isConverting() const noexcept;

    /**
     * @brief Returns true if a map material scan operation is currently in progress.
     */
    bool isScanningMap() const noexcept;

    /**
     * @brief Returns true if a local material source scan operation is currently in progress.
     */
    bool isScanningSources() const noexcept;

    /**
     * @brief Access or replace the common prerequisite service.
     */
    std::shared_ptr<Common::ImportPrerequisiteService> prerequisiteService() const;
    void setPrerequisiteService(std::shared_ptr<Common::ImportPrerequisiteService> service);

signals:
    void isConvertingChanged(bool converting);
    void isScanningMapChanged(bool scanning);
    void isScanningSourcesChanged(bool scanning);

private:
    std::shared_ptr<Common::ImportPrerequisiteService> m_prerequisiteService;
    mutable std::mutex m_mutex;
    Async::TaskHandle m_activeTaskHandle;
    Async::TaskHandle m_activeScanHandle;
    Async::TaskHandle m_activeSourceScanHandle;
    std::atomic<bool> m_isConverting{false};
    std::atomic<bool> m_isScanningMap{false};
    std::atomic<bool> m_isScanningSources{false};
};

} // namespace Application::Material
