#pragma once

#include <memory>
#include <vector>
#include "Core/Path/FilesystemPath.h"
#include <QString>
#include <QStringList>

namespace Domain::Package {
class VpkIndex;
}

namespace Workflow::Particle {

/**
 * @brief Input options for running the particle import and compilation workflow.
 */
struct ParticleImportOptions {
    Core::Path::FilesystemPath source1GameDir;
    Core::Path::FilesystemPath s1GameInfoDir;
    Core::Path::FilesystemPath cs2BaseDir;
    QString addonName;
    std::vector<Core::Path::FilesystemPath> sourcePcfPaths;
    /// Optional game-relative PCF paths (e.g., "particles/burning_fx.pcf" scanned from a BSP manifest)
    /// resolved via localSearchRoots -> extraPackArchives -> searchTargets + vpkIndex.
    QStringList pcfRelativePaths;
    bool allowDepthBlend = true;
    bool disableDiffuse = false;
    Core::Path::FilesystemPath resourceCompilerExe;
    // Per-tool timeout override in milliseconds; 0 keeps the tool default (120 s).
    int toolTimeoutMs = 0;
    std::shared_ptr<const Domain::Package::VpkIndex> vpkIndex;
    std::shared_ptr<const Domain::Package::VpkIndex> cs2Index;
    /// Optional local search roots (e.g. external asset directories) searched before Source 1 targets.
    std::vector<Core::Path::FilesystemPath> localSearchRoots;
    /// Optional extra pack archives (e.g. BSP embedded Pakfiles) searched before Source 1 targets.
    std::vector<Core::Path::FilesystemPath> extraPackArchives;

    Core::Path::FilesystemPath sourcePcfPath() const {
        return sourcePcfPaths.empty() ? Core::Path::FilesystemPath{} : sourcePcfPaths.front();
    }

    bool operator==(const ParticleImportOptions& other) const = default;
};

/**
 * @brief Aggregated outcome of a ParticleImportWorkflow execution.
 */
struct ParticleImportWorkflowResult {
    QStringList generatedVpcfFiles;
    QStringList generatedVtexFiles;
    QStringList generatedVmdlFiles;
    QStringList compiledVpcfCFiles;
    QStringList failedPcfFiles;
    QStringList warnings;
    int totalConverted = 0;
    int totalCompiled = 0;
    int totalFailed = 0;
    int totalTexturesExported = 0;
    int totalTexturesReusedCs2 = 0;
    int totalModelsConverted = 0;
    int totalModelsReusedCs2 = 0;
    int totalCascadedSystems = 0;

    bool operator==(const ParticleImportWorkflowResult& other) const = default;
};

} // namespace Workflow::Particle
