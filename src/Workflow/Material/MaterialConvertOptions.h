#pragma once

#include <memory>
#include <vector>

#include <QHash>
#include <QSet>
#include <QStringList>
#include <QVector>

#include "Core/Path/FilesystemPath.h"
#include "Domain/Game/SearchTarget.h"
#include "Domain/Material/MaterialConvertTypes.h"

namespace Domain::Package {
class PackArchivePool;
class VpkIndex;
}

namespace Workflow::Material {

/**
 * @brief Local source1import CS2 .vmat input carrying its texture lookup roots.
 */
struct LegacyVmatInput {
    QString canonicalVmatRelPath;
    Core::Path::FilesystemPath sourceVmatFile;
    std::vector<Core::Path::FilesystemPath> textureRoots;
    std::vector<Core::Path::FilesystemPath> virtualMaterialRoots;
};

/**
 * @brief Input options for MaterialConvertWorkflow::execute.
 */
struct MaterialConvertOptions {
    std::vector<Domain::Game::SearchTarget> searchTargets;
    Core::Path::FilesystemPath destContentDir;
    Core::Path::FilesystemPath cs2BaseDir;
    std::shared_ptr<const Domain::Package::VpkIndex> vpkIndex;
    std::shared_ptr<const Domain::Package::VpkIndex> cs2Index;
    Domain::Package::PackArchivePool* archivePool = nullptr;

    QStringList materialRelativePaths;
    QVector<LegacyVmatInput> legacyVmatInputs;
    QStringList explicitSpriteVmtPaths;
    QStringList skyboxNames;

    /// Optional direct disk-path overrides keyed by normalized relative path (e.g. "materials/foo.vmt").
    QHash<QString, Core::Path::FilesystemPath> directAssetOverrides;
    /// Optional local parent directories of external "materials/" hierarchies searched before Source 1 targets.
    std::vector<Core::Path::FilesystemPath> localSearchRoots;
    /// Optional directories treated as virtual "materials/" roots for loose files outside a standard materials/ tree.
    std::vector<Core::Path::FilesystemPath> virtualMaterialRoots;
    /// Optional additional pack archives (e.g., source .bsp Pakfiles) searched before Source 1 targets.
    std::vector<Core::Path::FilesystemPath> extraPackArchives;

    Domain::Material::MaterialTranslatePolicy translatePolicy;
    Domain::Material::MaterialUsage defaultMaterialUsage = Domain::Material::MaterialUsage::WorldSurface;
    /// Normalized lowercase relative material paths (e.g. "materials/foo/bar.vmt") requiring F_SECONDARY_UV.
    QSet<QString> forceSecondaryUvMaterials;
    bool overwriteNativeAssets = false;
    bool compileResources = true;
    bool cleanupOnFailure = true;
    bool regularMaterialsOnly = false;
    /// When true, explicit skyboxNames run on Track C even when regularMaterialsOnly is true.
    bool allowExplicitSkyboxes = false;
};

/**
 * @brief Aggregated result statistics and output paths from MaterialConvertWorkflow::execute.
 */
struct MaterialConvertResult {
    int totalRequested = 0;
    int convertedMaterials = 0;
    int convertedSprites = 0;
    int convertedSkyboxes = 0;
    int skippedNative = 0;
    int skippedUnsupported = 0;
    int failedCount = 0;
    int compiledCount = 0;

    QStringList generatedFiles;
    QStringList compiledAssetPaths;
    QStringList warnings;
    QStringList errors;
};

} // namespace Workflow::Material
