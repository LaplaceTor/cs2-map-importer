#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>
#include <memory>
#include "Application/Environment/GameInstallationInfo.h"
#include "Application/Environment/VpkSignatureLeaseService.h"
#include "Core/Result/Result.h"

namespace Application::Environment {

/**
 * @brief Primary Application Service and Facade for Game and Steam environment operations.
 *
 * Orchestrates detection, validation, Steam interactions, and VPK leasing while
 * providing asynchronous, thread-safe APIs using UI-friendly DTOs.
 */
class GameEnvironmentService : public QObject {
    Q_OBJECT

public:
    explicit GameEnvironmentService(
        std::shared_ptr<VpkSignatureLeaseService> leaseService = nullptr,
        QObject* parent = nullptr);
    ~GameEnvironmentService() override = default;

    GameEnvironmentService(const GameEnvironmentService&) = delete;
    GameEnvironmentService& operator=(const GameEnvironmentService&) = delete;

    // Normalizes a local filesystem path or file:// URL (including malformed 2-slash Windows file://C:/... URLs)
    static QString cleanPath(const QString& pathOrUrl);

    // Expands files and directories (including file:// URLs) matching allowedExtensions into deduplicated native paths
    static QStringList expandSourcePaths(
        const QStringList& rawPaths,
        const QStringList& allowedExtensions);

    // Supported Source 1 game presentation names (Query)
    QStringList s1GameTypes() const;

    // Supported Source 2 game presentation names (Query)
    QStringList s2GameTypes() const;

    // Asynchronously detect all games across Steam libraries (off-UI-thread worker)
    void detectEnvironmentAsync(
        QObject* context,
        std::function<void(const Core::Result<DetectionResult>&)> callback,
        const QString& customSteamPath = QString());

    // Synchronous environment detection
    Core::Result<DetectionResult> detectEnvironment(
        const QString& customSteamPath = QString());

    // Asynchronously validate a Source 1 game directory or gameinfo.txt
    void validateSource1FolderAsync(
        const QString& typeName,
        const QString& pathOrUrl,
        QObject* context,
        std::function<void(const Core::Result<GameInstallationInfo>&)> callback);

    // Synchronous Source 1 validation
    Core::Result<GameInstallationInfo> validateSource1Folder(
        const QString& typeName,
        const QString& pathOrUrl);

    // Asynchronously validate a Source 2 game directory or gameinfo.gi
    void validateSource2FolderAsync(
        const QString& pathOrUrl,
        QObject* context,
        std::function<void(const Core::Result<GameInstallationInfo>&)> callback);

    // Synchronous Source 2 validation
    Core::Result<GameInstallationInfo> validateSource2Folder(
        const QString& pathOrUrl);

    // Validates game files via Steam client
    Core::Result<void> validateGameInSteam(const QString& typeName);

    // Lists addons found in Source 2 installation (Query)
    QStringList listSource2Addons(const QString& s2BasePath) const;
    QStringList listSource2Addons(const GameInstallationInfo& s2Installation) const;

    // Asynchronously lists addons found in the Source 2 installation (off-UI-thread worker)
    void listSource2AddonsAsync(
        const GameInstallationInfo& s2Installation,
        QObject* context,
        std::function<void(Core::Result<QStringList>)> callback);

    // VPK signature lease operations encapsulated in facade
    std::shared_ptr<VpkSignatureLeaseService> leaseService() const noexcept { return m_leaseService; }
    void setVpkSignatureLeaseService(std::shared_ptr<VpkSignatureLeaseService> service);
    bool isVpkLeaseHeld() const noexcept;
    VpkSignatureLeaseStatus vpkLeaseStatus() const noexcept;
    QString leasedVpkFilePath() const;
    Core::Result<VpkSignatureLeaseResult> updateVpkLease(const QString& s2BasePath);
    Core::Result<VpkSignatureLeaseResult> updateVpkLease(const GameInstallationInfo& s2Installation);
    Core::Result<VpkSignatureLeaseResult> retryVpkLease();

signals:
    void vpkLeaseStateChanged(bool isHeld, const QString& filePath);
    void vpkLeaseStatusChanged(Application::Environment::VpkSignatureLeaseStatus status, const QString& filePath, const QString& systemMessage);

private:
    void hookLeaseSignals();

    std::shared_ptr<VpkSignatureLeaseService> m_leaseService;
};

} // namespace Application::Environment
