#pragma once

#include <QString>
#include <QStringList>

#include "Application/Common/BaseImportDTOs.h"

namespace Application::Model {

/**
 * @brief User-level request DTO for native Source 1 to CS2 model import and compilation.
 */
struct ModelImportRequest : public Common::BaseImportRequest {
    QStringList sourceModelPaths;
    QStringList extraPackArchives;
    bool importPhysics = true;
    bool importAnimations = true;
    bool importAllLods = false;
    bool highPrecisionTangentsAndUvs = false;
    bool overwriteNativeAssets = false;
    bool skipModelMaterials = false;
    /// 0 = Off (Keep Original Skeleton), 1 = Constraint Drive, 2 = Direct Rebind.
    int characterRigMode = 0;

    bool operator==(const ModelImportRequest& other) const = default;
};

/**
 * @brief User-level outcome DTO of a model import and compilation operation.
 */
struct ModelImportResultDTO {
    int totalRequested = 0;
    int convertedModels = 0;
    int skippedNative = 0;
    int failedModels = 0;
    int convertedMaterials = 0;
    int skippedNativeMaterials = 0;
    int compiledCount = 0;
    QStringList generatedVmdlFiles;
    QStringList generatedFbxFiles;
    QStringList compiledAssetPaths;
    QStringList warnings;
    QStringList errors;

    bool operator==(const ModelImportResultDTO& other) const = default;
};

/**
 * @brief User-level request DTO for scanning referenced models from Source 1 map files.
 */
struct MapModelScanRequest {
    QStringList mapPaths;
    QString source1GameDir;
    QString s1GameInfoDir;

    bool operator==(const MapModelScanRequest& other) const = default;
};

/**
 * @brief User-level outcome DTO of a map model scan operation.
 */
struct MapModelScanResultDTO {
    QStringList modelRelativePaths;
    QStringList extraPackArchives;
    QStringList warnings;
    int scannedMapCount = 0;

    bool operator==(const MapModelScanResultDTO& other) const = default;
};

} // namespace Application::Model
