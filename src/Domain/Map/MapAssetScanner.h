#pragma once

#include <vector>

#include <QStringList>

#include "Core/Async/CancellationToken.h"
#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"

namespace Domain::Map {

/**
 * @brief Options controlling map material scanning for Source 1 VMF and BSP files.
 */
struct MapMaterialScanOptions {
    /// Additional base directories searched when resolving relative func_instance "file" paths (e.g., S1 maps/).
    std::vector<Core::Path::FilesystemPath> instanceSearchDirs;
    Core::Async::CancellationToken token;
    int maxInstanceDepth = 8;
};

/**
 * @brief Deterministic material and skybox references extracted from a Source 1 map file.
 */
struct MapMaterialScanResult {
    /// Normalized, deduplicated relative material paths ("materials/...vmt") in discovery order.
    QStringList materialRelativePaths;
    /// Normalized, deduplicated skybox base names (e.g., "sky_dust") in discovery order.
    QStringList skyboxNames;
    /// Non-fatal warnings (e.g., missing func_instance sub-VMF, recursion depth limit, cyclic instance).
    QStringList warnings;
    bool isBsp = false;
    int instancesScanned = 0;
};

/**
 * @brief Options controlling map model scanning for Source 1 VMF and BSP files.
 */
struct MapModelScanOptions {
    /// Additional base directories searched when resolving relative func_instance "file" paths (e.g., S1 maps/).
    std::vector<Core::Path::FilesystemPath> instanceSearchDirs;
    Core::Async::CancellationToken token;
    int maxInstanceDepth = 8;
};

/**
 * @brief Deterministic model references extracted from a Source 1 map file.
 */
struct MapModelScanResult {
    /// Normalized, deduplicated relative model paths ("models/.../*.mdl") in discovery order.
    QStringList modelRelativePaths;
    /// Non-fatal warnings (e.g., missing func_instance sub-VMF, recursion depth limit, cyclic instance).
    QStringList warnings;
    bool isBsp = false;
    int instancesScanned = 0;
};

/**
 * @brief Options controlling BSP particle manifest scanning.
 */
struct MapParticleScanOptions {
    Core::Async::CancellationToken token;
};

/**
 * @brief Deterministic particle (.pcf) references extracted from a Source 1 BSP map file.
 */
struct MapParticleScanResult {
    /// Normalized, deduplicated relative PCF paths ("particles/.../*.pcf") in discovery order.
    QStringList pcfRelativePaths;
    /// Non-fatal warnings (e.g., manifest parse issues).
    QStringList warnings;
    bool isBsp = true;
    int manifestsParsed = 0;
    int packedPcfCount = 0;
};

/**
 * @brief Pure Domain scanner extracting material, skybox, model, and BSP particle references from Source 1 maps.
 *
 * Follows Valve's source1import (CVMFtoVMAP) rules:
 * - Brush sides (VMF solid/side "material"; BSP LUMP_TEXDATA via TextureSource unpatching)
 * - World & skybox entities (world "skyname", skybox_swapper "SkyboxName", world "detailmaterial")
 * - Decals, overlays, ropes, screen overlays, and static material override KVs with a pure-integer value guard
 * - Static props (BSP LUMP_GAME_LUMP 'sprp') and entity "model" KVs filtered strictly to ".mdl"
 * - BSP particle manifests (maps/<map>_particles.txt inside BSP PakFile or sibling on disk) and packed .pcf files
 * - Recursive func_instance sub-VMF scanning with depth and cycle protection
 * - Explicitly skips sprite/beam/particle-effect entities and VTF-only texturename KVs during material/model scans
 */
class MapAssetScanner {
public:
    static Core::Result<MapMaterialScanResult> scanMaterials(
        const Core::Path::FilesystemPath& mapPath,
        const MapMaterialScanOptions& options = {});

    static Core::Result<MapMaterialScanResult> scanVmfMaterials(
        const Core::Path::FilesystemPath& vmfPath,
        const MapMaterialScanOptions& options = {});

    static Core::Result<MapMaterialScanResult> scanBspMaterials(
        const Core::Path::FilesystemPath& bspPath,
        const MapMaterialScanOptions& options = {});

    static Core::Result<MapModelScanResult> scanModels(
        const Core::Path::FilesystemPath& mapPath,
        const MapModelScanOptions& options = {});

    static Core::Result<MapModelScanResult> scanVmfModels(
        const Core::Path::FilesystemPath& vmfPath,
        const MapModelScanOptions& options = {});

    static Core::Result<MapModelScanResult> scanBspModels(
        const Core::Path::FilesystemPath& bspPath,
        const MapModelScanOptions& options = {});

    static Core::Result<MapParticleScanResult> scanBspParticles(
        const Core::Path::FilesystemPath& bspPath,
        const MapParticleScanOptions& options = {});
};

} // namespace Domain::Map
