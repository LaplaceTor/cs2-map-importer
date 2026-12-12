#pragma once

#include <QString>
#include <QStringList>

#include "Application/Common/BaseImportDTOs.h"

namespace Application::Material {

/**
 * @brief User-level request DTO for Source 1 material, sprite, and skybox conversion.
 */
struct MaterialConvertRequest : public Common::BaseImportRequest {
    QStringList sourceMaterialPaths;
    QStringList materialRelativePaths;
    QStringList explicitSpriteVmtPaths;
    QStringList skyboxNames;
    QStringList extraPackArchives;
    bool preserveDetailViaComplex = true;
    bool overwriteNativeAssets = false;
    bool compileResources = true;
    bool regularMaterialsOnly = false;
    bool allowExplicitSkyboxes = false;

    bool operator==(const MaterialConvertRequest& other) const = default;
};

/**
 * @brief User-level request DTO for scanning and pre-filtering local .vmt / legacy_import .vmat sources.
 */
struct MaterialSourceScanRequest {
    QStringList rawPaths;

    bool operator==(const MaterialSourceScanRequest& other) const = default;
};

/**
 * @brief User-level outcome DTO of a local material source scan operation.
 */
struct MaterialSourceScanResultDTO {
    QStringList acceptedPaths;
    int filteredVmatCount = 0;

    bool operator==(const MaterialSourceScanResultDTO& other) const = default;
};

/**
 * @brief User-level request DTO for scanning referenced materials and skyboxes from Source 1 map files.
 */
struct MapMaterialScanRequest {
    QStringList mapPaths;
    QString source1GameDir;
    QString s1GameInfoDir;

    bool operator==(const MapMaterialScanRequest& other) const = default;
};

/**
 * @brief User-level outcome DTO of a map material scan operation.
 */
struct MapMaterialScanResultDTO {
    QStringList materialRelativePaths;
    QStringList skyboxNames;
    QStringList extraPackArchives;
    QStringList warnings;
    int scannedMapCount = 0;

    bool operator==(const MapMaterialScanResultDTO& other) const = default;
};

/**
 * @brief User-level outcome DTO of a material conversion and compilation operation.
 */
struct MaterialConvertResultDTO {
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

    bool operator==(const MaterialConvertResultDTO& other) const = default;
};

} // namespace Application::Material
