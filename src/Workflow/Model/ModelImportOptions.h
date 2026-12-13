#pragma once

#include <memory>
#include <vector>

#include <QHash>
#include <QStringList>

#include "Core/Path/FilesystemPath.h"
#include "Domain/Game/SearchTarget.h"
#include "Domain/Model/ModelConvertConfig.h"

namespace Domain::Package {
class PackArchivePool;
class VpkIndex;
}

namespace Workflow::Model {

/**
 * @brief Input options for ModelImportWorkflow::execute.
 */
struct ModelImportOptions {
    std::vector<Domain::Game::SearchTarget> searchTargets;
    Core::Path::FilesystemPath destContentDir;
    Core::Path::FilesystemPath cs2BaseDir;
    std::shared_ptr<const Domain::Package::VpkIndex> vpkIndex;
    std::shared_ptr<const Domain::Package::VpkIndex> cs2Index;
    Domain::Package::PackArchivePool* archivePool = nullptr;

    /// Normalized relative model paths (e.g. "models/props/cs_office/file_cabinet1.mdl").
    QStringList modelRelativePaths;
    /// Optional direct disk-path overrides keyed by normalized relative model path.
    QHash<QString, Core::Path::FilesystemPath> directModelOverrides;
    /// Optional local parent directories searched before Source 1 targets (for loose companion files).
    std::vector<Core::Path::FilesystemPath> localSearchRoots;
    /// Optional additional pack archives (e.g., source .bsp Pakfiles) searched before Source 1 targets.
    std::vector<Core::Path::FilesystemPath> extraPackArchives;

    Domain::Model::ModelConvertConfig convertConfig;
    bool overwriteNativeAssets = false;
    bool skipModelMaterials = false;
    bool compileResources = true;
    bool cleanupOnFailure = true;
};

/**
 * @brief Aggregated result statistics and output paths from ModelImportWorkflow::execute.
 */
struct ModelImportResult {
    int totalRequested = 0;
    int convertedModels = 0;
    int skippedNative = 0;
    int failedModels = 0;
    int convertedMaterials = 0;
    int skippedNativeMaterials = 0;
    int compiledCount = 0;

    QStringList generatedVmdlFiles;
    QStringList generatedFbxFiles;
    QStringList generatedMaterialFiles;
    QStringList compilableFiles;
    QStringList allGeneratedFiles;
    QStringList compiledAssetPaths;
    QStringList warnings;
    QStringList errors;
};

} // namespace Workflow::Model
