#include <QCoreApplication>
#include "Application/Environment/GameEnvironmentService.h"
#include "Application/Environment/GameDetectService.h"
#include "Application/Environment/SteamService.h"
#include "Application/Async/AsyncTaskRunner.h"
#include "Domain/Game/GameRegistry.h"
#include "Domain/Game/GameType.h"
#include "Domain/Game/GameInstallationResolver.h"
#include "Core/FileSystem/FileSystem.h"
#include "Core/Path/PathUtils.h"
#include <QDir>
#include <QUrl>
#include <utility>

namespace Application::Environment {

namespace {

Domain::Game::GameType resolveGameTypeFromName(const QString& typeName)
{
    if (const auto* def = Domain::Game::GameRegistry::findByNameOrAlias(typeName)) {
        return def->type;
    }
    const QString lower = typeName.trimmed().toLower();
    if (lower == QStringLiteral("cs: global offensive")) {
        return Domain::Game::GameType::CSGO;
    }
    if (lower == QStringLiteral("custom game") ||
        lower == QStringLiteral("other") ||
        lower == QStringLiteral("other source 1 game")) {
        return Domain::Game::GameType::Custom;
    }
    return Domain::Game::GameType::Unknown;
}

Core::Result<GameInstallationInfo> resolveSource1Info(
    Domain::Game::GameType type,
    const QString& normalizedPath)
{
    Core::Path::FilesystemPath fsPath(normalizedPath);
    auto resolvedResult = (type == Domain::Game::GameType::Custom)
        ? Domain::Game::GameInstallationResolver::inspectGameInfo(fsPath)
        : Domain::Game::GameInstallationResolver::resolveSource1(type, fsPath);

    if (!resolvedResult.isSuccess()) {
        return resolvedResult.propagateNonSuccess<GameInstallationInfo>();
    }
    return Core::Result<GameInstallationInfo>::success(
        toInstallationInfo(resolvedResult.value()));
}

Core::Result<GameInstallationInfo> resolveSource2Info(
    const QString& normalizedPath,
    Domain::Game::GameType hintType)
{
    Core::Path::FilesystemPath fsPath(normalizedPath);
    auto resolvedResult = Domain::Game::GameInstallationResolver::resolveSource2(fsPath, hintType);
    if (!resolvedResult.isSuccess()) {
        return resolvedResult.propagateNonSuccess<GameInstallationInfo>();
    }
    return Core::Result<GameInstallationInfo>::success(
        toInstallationInfo(resolvedResult.value()));
}

} // anonymous namespace

GameEnvironmentService::GameEnvironmentService(
    std::shared_ptr<VpkSignatureLeaseService> leaseService,
    QObject* parent)
    : QObject(parent)
    , m_leaseService(leaseService ? std::move(leaseService) : std::make_shared<VpkSignatureLeaseService>())
{
    hookLeaseSignals();
}

void GameEnvironmentService::hookLeaseSignals()
{
    if (m_leaseService) {
        connect(m_leaseService.get(), &VpkSignatureLeaseService::leaseStateChanged,
                this, &GameEnvironmentService::vpkLeaseStateChanged, Qt::UniqueConnection);
        connect(m_leaseService.get(), &VpkSignatureLeaseService::leaseStatusChanged,
                this, &GameEnvironmentService::vpkLeaseStatusChanged, Qt::UniqueConnection);
    }
}

void GameEnvironmentService::setVpkSignatureLeaseService(std::shared_ptr<VpkSignatureLeaseService> service)
{
    if (m_leaseService) {
        disconnect(m_leaseService.get(), nullptr, this, nullptr);
    }

    m_leaseService = service ? std::move(service) : std::make_shared<VpkSignatureLeaseService>();
    hookLeaseSignals();
}

bool GameEnvironmentService::isVpkLeaseHeld() const noexcept
{
    return m_leaseService ? m_leaseService->isLeaseHeld() : false;
}

VpkSignatureLeaseStatus GameEnvironmentService::vpkLeaseStatus() const noexcept
{
    return m_leaseService ? m_leaseService->currentStatus() : VpkSignatureLeaseStatus::Inactive;
}

QString GameEnvironmentService::leasedVpkFilePath() const
{
    return m_leaseService ? m_leaseService->leasedFilePath() : QString();
}

QStringList GameEnvironmentService::s1GameTypes() const
{
    return Domain::Game::GameRegistry::displayNamesForEngine(Domain::Game::EngineType::Source1);
}

QStringList GameEnvironmentService::s2GameTypes() const
{
    return Domain::Game::GameRegistry::displayNamesForEngine(Domain::Game::EngineType::Source2);
}

QString GameEnvironmentService::cleanPath(const QString& pathOrUrl)
{
    QString trimmed = pathOrUrl.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }
    if (trimmed.startsWith(QStringLiteral("file:"), Qt::CaseInsensitive)) {
        // Normalize malformed Windows file URLs with only 2 slashes, e.g. file://C:/...
        // where index 7 is the drive letter and index 8 is ':'.
        // This avoids QUrl interpreting the drive letter as a hostname.
        if (trimmed.size() >= 9 &&
            (trimmed.at(5) == QLatin1Char('/') || trimmed.at(5) == QLatin1Char('\\')) &&
            (trimmed.at(6) == QLatin1Char('/') || trimmed.at(6) == QLatin1Char('\\')) &&
            trimmed.at(7).isLetter() &&
            trimmed.at(8) == QLatin1Char(':')) {
            trimmed = QStringLiteral("file:///") + trimmed.mid(7);
        }

        QUrl url(trimmed);
        const QString local = url.toLocalFile();
        if (!local.isEmpty()) {
            trimmed = local;
        }
    }
    return Core::Path::PathUtils::normalize(trimmed);
}

QStringList GameEnvironmentService::expandSourcePaths(
    const QStringList& rawPaths,
    const QStringList& allowedExtensions)
{
    QStringList cleanedPaths;
    cleanedPaths.reserve(rawPaths.size());
    for (const QString& raw : rawPaths) {
        const QString cleaned = cleanPath(raw);
        if (!cleaned.isEmpty()) {
            cleanedPaths.append(cleaned);
        }
    }
    return Core::FileSystem::FileSystem::collectFilesByExtension(
        cleanedPaths,
        allowedExtensions,
        {},
        nullptr,
        /*nativeSeparators=*/true,
        /*includeMissingMatchingFiles=*/false);
}

void GameEnvironmentService::detectEnvironmentAsync(
    QObject* context,
    std::function<void(const Core::Result<DetectionResult>&)> callback,
    const QString& customSteamPath)
{
    GameDetectService::detectEnvironmentAsync(context, std::move(callback), customSteamPath);
}

Core::Result<DetectionResult> GameEnvironmentService::detectEnvironment(
    const QString& customSteamPath)
{
    return GameDetectService::detectEnvironment(customSteamPath);
}

void GameEnvironmentService::validateSource1FolderAsync(
    const QString& typeName,
    const QString& pathOrUrl,
    QObject* context,
    std::function<void(const Core::Result<GameInstallationInfo>&)> callback)
{
    QString normalizedPath = cleanPath(pathOrUrl);
    Domain::Game::GameType type = resolveGameTypeFromName(typeName);
    QString effectiveName = typeName.trimmed().isEmpty() ? QStringLiteral("Source 1") : typeName.trimmed();
    QString taskName = QCoreApplication::translate("GameEnvironmentService", "Validate %1").arg(effectiveName);

    (void)Application::Async::AsyncTaskRunner::runSystemTask<GameInstallationInfo>(
        taskName,
        context,
        [type, normalizedPath, effectiveName](const Application::Async::SystemTaskLog& sysLog) -> Core::Result<GameInstallationInfo> {
            sysLog.info(QStringLiteral("Starting validation for %1 at: %2").arg(effectiveName, normalizedPath));
            if (normalizedPath.isEmpty()) {
                const QString errMsg = QStringLiteral("Target path is empty, validation skipped");
                sysLog.warning(errMsg);
                return Core::Result<GameInstallationInfo>::skipped(errMsg);
            }

            auto res = resolveSource1Info(type, normalizedPath);
            if (res.isSuccess()) {
                sysLog.info(QStringLiteral("Validation completed successfully: %1").arg(res.value().displayName));
                return res;
            }

            sysLog.error(QStringLiteral("Validation failed for %1 at: %2: %3").arg(effectiveName, normalizedPath, res.message()));
            return res;
        },
        std::move(callback));
}

Core::Result<GameInstallationInfo> GameEnvironmentService::validateSource1Folder(
    const QString& typeName,
    const QString& pathOrUrl)
{
    QString normalizedPath = cleanPath(pathOrUrl);
    if (normalizedPath.isEmpty()) {
        return Core::Result<GameInstallationInfo>::failure(Core::Error::ErrorCode::InvalidArgument, QCoreApplication::translate("GameEnvironmentService", "Target path is empty"));
    }

    auto res = resolveSource1Info(resolveGameTypeFromName(typeName), normalizedPath);
    if (!res.isSuccess()) {
        return Core::Result<GameInstallationInfo>::failure(res.error(), QCoreApplication::translate("GameEnvironmentService", "Source 1 validation failed"));
    }
    return res;
}

void GameEnvironmentService::validateSource2FolderAsync(
    const QString& pathOrUrl,
    QObject* context,
    std::function<void(const Core::Result<GameInstallationInfo>&)> callback)
{
    QString normalizedPath = cleanPath(pathOrUrl);

    (void)Application::Async::AsyncTaskRunner::runSystemTask<GameInstallationInfo>(
        QCoreApplication::translate("GameEnvironmentService", "Validate Source 2"),
        context,
        [normalizedPath](const Application::Async::SystemTaskLog& sysLog) -> Core::Result<GameInstallationInfo> {
            sysLog.info(QStringLiteral("Starting Source 2 validation at: %1").arg(normalizedPath));
            if (normalizedPath.isEmpty()) {
                const QString errMsg = QStringLiteral("Target path is empty, validation skipped");
                sysLog.warning(errMsg);
                return Core::Result<GameInstallationInfo>::skipped(errMsg);
            }

            auto res = resolveSource2Info(normalizedPath, Domain::Game::GameType::Unknown);
            if (res.isSuccess()) {
                sysLog.info(QStringLiteral("Validation completed successfully: %1").arg(res.value().displayName));
                return res;
            }

            sysLog.error(QStringLiteral("Validation failed for Source 2 at: %1: %2").arg(normalizedPath, res.message()));
            return res;
        },
        std::move(callback));
}

Core::Result<GameInstallationInfo> GameEnvironmentService::validateSource2Folder(
    const QString& pathOrUrl)
{
    QString normalizedPath = cleanPath(pathOrUrl);
    if (normalizedPath.isEmpty()) {
        return Core::Result<GameInstallationInfo>::failure(Core::Error::ErrorCode::InvalidArgument, QCoreApplication::translate("GameEnvironmentService", "Target path is empty"));
    }

    auto res = resolveSource2Info(normalizedPath, Domain::Game::GameType::CS2);
    if (!res.isSuccess()) {
        return Core::Result<GameInstallationInfo>::failure(res.error(), QCoreApplication::translate("GameEnvironmentService", "Source 2 validation failed"));
    }
    return res;
}

Core::Result<void> GameEnvironmentService::validateGameInSteam(const QString& typeName)
{
    Domain::Game::GameType type = resolveGameTypeFromName(typeName);
    return SteamService::validateGameFiles(type);
}

QStringList GameEnvironmentService::listSource2Addons(const QString& s2BasePath) const
{
    if (s2BasePath.isEmpty()) {
        return QStringList();
    }
    Core::Path::FilesystemPath fsPath(cleanPath(s2BasePath));
    return Domain::Game::GameInstallationResolver::listSource2Addons(fsPath);
}

QStringList GameEnvironmentService::listSource2Addons(const GameInstallationInfo& s2Installation) const
{
    return listSource2Addons(s2Installation.basePath);
}

void GameEnvironmentService::listSource2AddonsAsync(
    const GameInstallationInfo& s2Installation,
    QObject* context,
    std::function<void(Core::Result<QStringList>)> callback)
{
    const QString basePath = cleanPath(s2Installation.basePath);

    (void)Application::Async::AsyncTaskRunner::runSystemTask<QStringList>(
        QCoreApplication::translate("GameEnvironmentService", "List Source 2 Addons"),
        context,
        [basePath](const Application::Async::SystemTaskLog& sysLog) -> Core::Result<QStringList> {
            if (basePath.isEmpty()) {
                const QString errMsg = QStringLiteral("Source 2 base path is empty, addon listing skipped");
                sysLog.warning(errMsg);
                return Core::Result<QStringList>::skipped(errMsg);
            }
            sysLog.info(QStringLiteral("Scanning addons under: %1").arg(basePath));
            Core::Path::FilesystemPath fsPath(basePath);
            return Core::Result<QStringList>::success(
                Domain::Game::GameInstallationResolver::listSource2Addons(fsPath));
        },
        std::move(callback));
}

Core::Result<VpkSignatureLeaseResult> GameEnvironmentService::updateVpkLease(const QString& s2BasePath)
{
    if (!m_leaseService) {
        VpkSignatureLeaseResult res{VpkSignatureLeaseStatus::Inactive, QCoreApplication::translate("GameEnvironmentService", "VPK signature lease service is unavailable"), QString()};
        return Core::Result<VpkSignatureLeaseResult>::failure(Core::Error::ErrorCode::InvalidState, res.systemMessage, QString(), res);
    }
    return m_leaseService->acquireLease(cleanPath(s2BasePath));
}

Core::Result<VpkSignatureLeaseResult> GameEnvironmentService::updateVpkLease(const GameInstallationInfo& s2Installation)
{
    if (!m_leaseService) {
        VpkSignatureLeaseResult res{VpkSignatureLeaseStatus::Inactive, QCoreApplication::translate("GameEnvironmentService", "VPK signature lease service is unavailable"), QString()};
        return Core::Result<VpkSignatureLeaseResult>::failure(Core::Error::ErrorCode::InvalidState, res.systemMessage, QString(), res);
    }
    return m_leaseService->updateInstallation(s2Installation);
}

Core::Result<VpkSignatureLeaseResult> GameEnvironmentService::retryVpkLease()
{
    if (!m_leaseService) {
        VpkSignatureLeaseResult res{VpkSignatureLeaseStatus::Inactive, QCoreApplication::translate("GameEnvironmentService", "VPK signature lease service is unavailable"), QString()};
        return Core::Result<VpkSignatureLeaseResult>::failure(Core::Error::ErrorCode::InvalidState, res.systemMessage, QString(), res);
    }
    return m_leaseService->retryLease();
}

} // namespace Application::Environment
