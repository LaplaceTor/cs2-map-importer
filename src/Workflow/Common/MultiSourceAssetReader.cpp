#include "Workflow/Common/MultiSourceAssetReader.h"

#include <QCoreApplication>
#include <QFileInfo>

#include "Core/Binary/BinaryReader.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/FileSystem.h"

namespace Workflow::Common {

MultiSourceAssetReader::MultiSourceAssetReader(
    MultiSourceAssetReaderConfig config,
    Domain::Package::PackArchivePool& pool,
    const Core::Async::CancellationToken& token)
    : m_config(std::move(config))
    , m_pool(pool)
    , m_token(token)
{
}

Core::Result<LoadedAsset> MultiSourceAssetReader::readLooseFile(const Core::Path::FilesystemPath& filePath) const
{
    Core::Error::ExecutionContext readCtx{
        .stage = QStringLiteral("Reading loose asset"),
        .resourcePath = filePath.toString()
    };
    auto bytesRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<QByteArray> {
        return Core::Result<QByteArray>::success(
            Core::FileSystem::FileSystem::readAll(filePath.toString()));
    }, readCtx);
    if (!bytesRes.isSuccess()) {
        return bytesRes.propagateNonSuccess<LoadedAsset>();
    }
    return Core::Result<LoadedAsset>::success(
        LoadedAsset{Domain::Asset::AssetMatchKind::LooseFile, std::move(bytesRes.value())});
}

Core::Result<LoadedAsset> MultiSourceAssetReader::locateAndRead(
    const QString& relativePath,
    bool checkCs2Native,
    const std::optional<Core::Path::FilesystemPath>& directOverride,
    const std::optional<Core::Path::FilesystemPath>& siblingDir)
{
    if (m_token.isCancelled()) {
        return Core::Result<LoadedAsset>::cancelled();
    }

    const QString normalizedKey = Domain::Asset::AssetLocateStrategy::normalizeRelativePath(relativePath);
    if (normalizedKey.isEmpty()) {
        return Core::Result<LoadedAsset>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("MultiSourceAssetReader", "Asset relative path is empty."));
    }

    const Domain::Package::VpkIndex* effectiveCs2Index =
        (checkCs2Native && !m_config.overwriteNativeAssets) ? m_config.cs2Index : nullptr;

    if (effectiveCs2Index && effectiveCs2Index->hasCs2NativeAsset(normalizedKey)) {
        return Core::Result<LoadedAsset>::success(LoadedAsset{Domain::Asset::AssetMatchKind::NativeCs2, {}});
    }

    // 1. Explicit per-call direct override
    if (directOverride.has_value() && !directOverride->isEmpty() && directOverride->exists()) {
        return readLooseFile(*directOverride);
    }

    // 1b. Configured direct asset overrides map
    if (m_config.directAssetOverrides != nullptr) {
        if (const auto it = m_config.directAssetOverrides->constFind(normalizedKey);
            it != m_config.directAssetOverrides->constEnd() && it.value().exists()) {
            return readLooseFile(it.value());
        }
    }

    // 2. Sibling file next to an external loose asset (e.g. foo.vvd next to foo.mdl)
    if (siblingDir.has_value() && !siblingDir->isEmpty()) {
        const QString fileName = QFileInfo(normalizedKey).fileName();
        const auto candidate = siblingDir->resolveBelow(fileName);
        if (candidate.has_value() && Core::FileSystem::FileSystem::isFile(candidate->toString())) {
            return readLooseFile(*candidate);
        }
    }

    // 3. Local virtual Source 1 roots
    if (m_config.localSearchRoots != nullptr) {
        for (const auto& localRoot : *m_config.localSearchRoots) {
            if (m_token.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled();
            }
            const auto resolvedOpt = localRoot.resolveBelow(normalizedKey);
            if (resolvedOpt.has_value() && Core::FileSystem::FileSystem::isFile(resolvedOpt->toString())) {
                return readLooseFile(*resolvedOpt);
            }
        }
    }

    // 4. Virtual "materials/" roots for loose files outside any "materials/" hierarchy
    if (m_config.virtualMaterialRoots != nullptr && !m_config.virtualMaterialRoots->empty()
        && normalizedKey.startsWith(QStringLiteral("materials/"))) {
        const QString subRel = normalizedKey.mid(10);
        if (!subRel.isEmpty()) {
            for (const auto& vRoot : *m_config.virtualMaterialRoots) {
                if (m_token.isCancelled()) {
                    return Core::Result<LoadedAsset>::cancelled();
                }
                const auto resolvedOpt = vRoot.resolveBelow(subRel);
                if (resolvedOpt.has_value() && Core::FileSystem::FileSystem::isFile(resolvedOpt->toString())) {
                    return readLooseFile(*resolvedOpt);
                }
            }
        }
    }

    // 5. Extra pack archives (e.g. source .bsp embedded Pakfiles)
    if (m_config.extraPackArchives != nullptr) {
        for (const auto& packPath : *m_config.extraPackArchives) {
            if (m_token.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled();
            }
            if (packPath.isEmpty() || !packPath.exists()) {
                continue;
            }
            const QString packKey = packPath.toString().toLower();
            if (m_failedExtraPacks.contains(packKey)) {
                continue;
            }

            auto archiveRes = m_pool.getOrOpen(packPath, m_token);
            if (archiveRes.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled(archiveRes.message());
            }
            if (archiveRes.isFailure() || !archiveRes.value()) {
                m_failedExtraPacks.insert(packKey);
                if (m_config.warningCallback) {
                    m_config.warningCallback(QCoreApplication::translate(
                        "MultiSourceAssetReader",
                        "Unable to open embedded pack archive '%1' (%2); falling back to Source 1 search targets")
                        .arg(packPath.toString(), archiveRes.message()));
                }
                continue;
            }

            auto entryRes = archiveRes.value()->readEntry(normalizedKey);
            if (entryRes.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled(entryRes.message());
            }
            if (entryRes.isSuccess()) {
                return Core::Result<LoadedAsset>::success(LoadedAsset{
                    Domain::Asset::AssetMatchKind::PackEntry,
                    Core::Binary::toQByteArray(entryRes.value()),
                });
            }
            if (entryRes.errorCode() != Core::Error::ErrorCode::EntryNotFound) {
                return Core::Result<LoadedAsset>::failure(entryRes.error(), entryRes.message());
            }
        }
    }

    // 6. Configured Source 1 search targets (directories + VPKs)
    static const std::vector<Domain::Game::SearchTarget> kEmptyTargets;
    const auto& targets = m_config.searchTargets != nullptr ? *m_config.searchTargets : kEmptyTargets;
    auto locateRes = Domain::Asset::AssetLocateStrategy::locate(
        normalizedKey,
        targets,
        m_pool,
        m_config.vpkIndex,
        effectiveCs2Index,
        m_token);
    if (!locateRes.isSuccess()) {
        return locateRes.propagateNonSuccess<LoadedAsset>();
    }

    const auto& outcome = locateRes.value();
    if (outcome.kind == Domain::Asset::AssetMatchKind::NativeCs2
        || outcome.kind == Domain::Asset::AssetMatchKind::NotFound
        || !outcome.location.has_value()) {
        return Core::Result<LoadedAsset>::success(LoadedAsset{outcome.kind, {}});
    }

    const auto& loc = *outcome.location;
    if (!loc.isInsidePack) {
        return readLooseFile(loc.looseFilePath);
    }

    auto archiveRes = m_pool.getOrOpen(loc.sourceTargetPath, m_token);
    if (!archiveRes.isSuccess()) {
        return archiveRes.propagateNonSuccess<LoadedAsset>();
    }
    if (!archiveRes.value()) {
        return Core::Result<LoadedAsset>::failure(
            Core::Error::ErrorCode::ArchiveOpenFailed,
            QCoreApplication::translate("MultiSourceAssetReader", "Pack archive instance is null"),
            loc.sourceTargetPath.toString());
    }

    auto entryRes = archiveRes.value()->readEntry(loc.relativePath);
    if (!entryRes.isSuccess()) {
        return entryRes.propagateNonSuccess<LoadedAsset>();
    }

    return Core::Result<LoadedAsset>::success(LoadedAsset{
        outcome.kind,
        Core::Binary::toQByteArray(entryRes.value()),
    });
}

Core::Result<QByteArray> MultiSourceAssetReader::readBytes(
    const QString& relativePath,
    const std::optional<Core::Path::FilesystemPath>& directOverride,
    const std::optional<Core::Path::FilesystemPath>& siblingDir)
{
    auto res = locateAndRead(relativePath, /*checkCs2Native=*/false, directOverride, siblingDir);
    if (!res.isSuccess()) {
        return res.propagateNonSuccess<QByteArray>();
    }
    if (res.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
        return Core::Result<QByteArray>::failure(
            Core::Error::ErrorCode::EntryNotFound,
            QCoreApplication::translate("MultiSourceAssetReader", "Asset not found: %1").arg(relativePath),
            relativePath);
    }
    return Core::Result<QByteArray>::success(std::move(res.value().bytes));
}

bool MultiSourceAssetReader::exists(const QString& relativePath, bool checkCs2Native)
{
    if (m_token.isCancelled()) {
        return false;
    }

    const QString normalizedKey = Domain::Asset::AssetLocateStrategy::normalizeRelativePath(relativePath);
    if (normalizedKey.isEmpty()) {
        return false;
    }

    if (m_config.directAssetOverrides != nullptr) {
        if (const auto it = m_config.directAssetOverrides->constFind(normalizedKey);
            it != m_config.directAssetOverrides->constEnd() && it.value().exists()) {
            return true;
        }
    }

    if (m_config.localSearchRoots != nullptr) {
        for (const auto& root : *m_config.localSearchRoots) {
            const auto resolved = root.resolveBelow(normalizedKey);
            if (resolved.has_value() && Core::FileSystem::FileSystem::isFile(resolved->toString())) {
                return true;
            }
        }
    }

    if (m_config.extraPackArchives != nullptr) {
        for (const auto& packPath : *m_config.extraPackArchives) {
            if (packPath.isEmpty() || !packPath.exists()) {
                continue;
            }
            const QString packKey = packPath.toString().toLower();
            if (m_failedExtraPacks.contains(packKey)) {
                continue;
            }
            auto archRes = m_pool.getOrOpen(packPath, m_token);
            if (archRes.isSuccess() && archRes.value()) {
                auto hasRes = archRes.value()->hasEntry(normalizedKey, m_token);
                if (hasRes.isSuccess() && hasRes.value()) {
                    return true;
                }
            }
        }
    }

    static const std::vector<Domain::Game::SearchTarget> kEmptyTargets;
    const auto& targets = m_config.searchTargets != nullptr ? *m_config.searchTargets : kEmptyTargets;
    const Domain::Package::VpkIndex* effectiveCs2Index =
        (checkCs2Native && !m_config.overwriteNativeAssets) ? m_config.cs2Index : nullptr;

    auto locRes = Domain::Asset::AssetLocateStrategy::locate(
        normalizedKey, targets, m_pool, m_config.vpkIndex, effectiveCs2Index, m_token);
    return locRes.isSuccess() && locRes.value().kind != Domain::Asset::AssetMatchKind::NotFound;
}

} // namespace Workflow::Common
