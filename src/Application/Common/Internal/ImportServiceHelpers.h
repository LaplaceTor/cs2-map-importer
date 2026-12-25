#pragma once

#include <QCoreApplication>
#include <QDir>
#include <QSet>
#include <QString>
#include <QStringList>

#include <vector>

#include "Application/Async/SystemTaskLog.h"
#include "Application/Common/BaseImportDTOs.h"
#include "Application/Environment/GameEnvironmentService.h"
#include "Core/Async/CancellationToken.h"
#include "Core/Error/Error.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Path/FilesystemPath.h"
#include "Core/Path/PathUtils.h"
#include "Core/Result/Result.h"
#include "Domain/Game/GameInstallationResolver.h"
#include "Domain/Game/SearchTarget.h"

namespace Application::Common::Internal {

inline QStringList cleanRelativeList(const QStringList& rawItems)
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

inline QStringList cleanLocalPathList(const QStringList& rawItems)
{
    QStringList cleaned;
    QSet<QString> seen;
    cleaned.reserve(rawItems.size());
    for (const QString& item : rawItems) {
        const QString path = Environment::GameEnvironmentService::cleanPath(item);
        if (path.isEmpty()) {
            continue;
        }
        const QString key = QDir::cleanPath(path).toLower();
        if (!seen.contains(key)) {
            seen.insert(key);
            cleaned.append(path);
        }
    }
    return cleaned;
}

inline std::vector<Core::Path::FilesystemPath> collectMapsSearchDirs(
    const QString& s1GameInfoDir,
    const QString& source1GameDir)
{
    std::vector<Core::Path::FilesystemPath> dirs;
    QSet<QString> seen;

    auto appendMapsDir = [&](const QString& baseDir) {
        if (baseDir.isEmpty()) {
            return;
        }
        const Core::Path::FilesystemPath mapsDir =
            Core::Path::FilesystemPath(baseDir) / QStringLiteral("maps");
        if (mapsDir.exists() && mapsDir.isDirectory()) {
            const QString key = Core::Path::PathUtils::normalizeSearchRoot(mapsDir.toString()).toLower();
            if (!seen.contains(key)) {
                seen.insert(key);
                dirs.push_back(mapsDir);
            }
        }
    };

    appendMapsDir(s1GameInfoDir);
    appendMapsDir(source1GameDir);
    return dirs;
}

inline std::vector<Domain::Game::SearchTarget> resolveSearchTargets(const ValidatedBaseImport& base)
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

/**
 * @brief Shared multi-map batch scan loop handling cancellation, per-map failure warnings,
 *        BSP extraPackArchives deduplication, and zero-map failure fallback.
 */
template <typename ResultDtoT, typename ScanSingleFn, typename MergeSingleFn>
Core::Result<ResultDtoT> runMapBatchScan(
    const QStringList& cleanedMapPaths,
    const QString& emptyInputMessage,
    const QString& cancelMessage,
    const QString& allFailedFallbackMessage,
    const Async::SystemTaskLog& sysLog,
    const Core::Async::CancellationToken& token,
    ScanSingleFn&& scanSingle,
    MergeSingleFn&& mergeSingle)
{
    if (cleanedMapPaths.isEmpty()) {
        return Core::Result<ResultDtoT>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            emptyInputMessage);
    }

    ResultDtoT dto;
    QSet<QString> seenPacks;
    QString firstErrorMsg;
    Core::Error::Error firstError;

    for (const QString& mapPath : cleanedMapPaths) {
        if (token.isCancelled()) {
            return Core::Result<ResultDtoT>::cancelled(cancelMessage);
        }

        auto scanRes = scanSingle(Core::Path::FilesystemPath(mapPath));
        if (scanRes.isCancelled()) {
            return Core::Result<ResultDtoT>::cancelled(scanRes.message());
        }
        if (scanRes.isFailure()) {
            const QString warn = QCoreApplication::translate("ImportServiceHelpers", "Failed to scan map '%1': %2")
                .arg(mapPath, scanRes.message());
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
        mergeSingle(single, dto);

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
        return Core::Result<ResultDtoT>::failure(
            firstError.isSuccess()
                ? Core::Error::Error(Core::Error::ErrorCode::OperationFailed, firstErrorMsg)
                : firstError,
            firstErrorMsg.isEmpty() ? allFailedFallbackMessage : firstErrorMsg);
    }

    return Core::Result<ResultDtoT>::success(std::move(dto));
}

} // namespace Application::Common::Internal
