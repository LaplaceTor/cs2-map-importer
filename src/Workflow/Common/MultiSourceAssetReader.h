#pragma once

#include <QByteArray>
#include <QHash>
#include <QSet>
#include <QString>

#include <functional>
#include <optional>
#include <vector>

#include "Core/Async/CancellationToken.h"
#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"
#include "Domain/Asset/AssetLocateStrategy.h"
#include "Domain/Game/SearchTarget.h"
#include "Domain/Package/PackArchivePool.h"
#include "Domain/Package/VpkIndex.h"

namespace Workflow::Common {

struct LoadedAsset {
    Domain::Asset::AssetMatchKind kind = Domain::Asset::AssetMatchKind::NotFound;
    QByteArray bytes;
};

struct MultiSourceAssetReaderConfig {
    const QHash<QString, Core::Path::FilesystemPath>* directAssetOverrides = nullptr;
    const std::vector<Core::Path::FilesystemPath>* localSearchRoots = nullptr;
    const std::vector<Core::Path::FilesystemPath>* virtualMaterialRoots = nullptr;
    const std::vector<Core::Path::FilesystemPath>* extraPackArchives = nullptr;
    const std::vector<Domain::Game::SearchTarget>* searchTargets = nullptr;
    const Domain::Package::VpkIndex* vpkIndex = nullptr;
    const Domain::Package::VpkIndex* cs2Index = nullptr;
    bool overwriteNativeAssets = false;
    std::function<void(const QString&)> warningCallback;
};

/**
 * @brief Unified priority-ordered in-memory asset reader across local overrides, sibling dirs,
 *        local/virtual search roots, extra pack archives (with bad-archive caching), and Source 1 targets.
 */
class MultiSourceAssetReader {
public:
    MultiSourceAssetReader(
        MultiSourceAssetReaderConfig config,
        Domain::Package::PackArchivePool& pool,
        const Core::Async::CancellationToken& token);

    Core::Result<LoadedAsset> locateAndRead(
        const QString& relativePath,
        bool checkCs2Native = false,
        const std::optional<Core::Path::FilesystemPath>& directOverride = std::nullopt,
        const std::optional<Core::Path::FilesystemPath>& siblingDir = std::nullopt);

    Core::Result<QByteArray> readBytes(
        const QString& relativePath,
        const std::optional<Core::Path::FilesystemPath>& directOverride = std::nullopt,
        const std::optional<Core::Path::FilesystemPath>& siblingDir = std::nullopt);

    bool exists(const QString& relativePath, bool checkCs2Native = false);

private:
    Core::Result<LoadedAsset> readLooseFile(const Core::Path::FilesystemPath& filePath) const;

    MultiSourceAssetReaderConfig m_config;
    Domain::Package::PackArchivePool& m_pool;
    Core::Async::CancellationToken m_token;
    QSet<QString> m_failedExtraPacks;
};

} // namespace Workflow::Common
