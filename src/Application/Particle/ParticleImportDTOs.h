#pragma once

#include <QString>
#include <QStringList>
#include "Application/Common/BaseImportDTOs.h"

namespace Application::Particle {

/**
 * @brief User-level request DTO for particle import and compilation.
 */
struct ParticleImportRequest : public Common::BaseImportRequest {
    QStringList sourcePcfPaths;
    /// Optional additional pack archives (e.g., source .bsp Pakfiles scanned via Map button).
    QStringList extraPackArchives;
    bool allowDepthBlend = true;
    bool disableDiffuse = false;

    QString sourcePcfPath() const {
        return sourcePcfPaths.isEmpty() ? QString() : sourcePcfPaths.first();
    }

    bool operator==(const ParticleImportRequest& other) const = default;
};

/**
 * @brief Request DTO for scanning BSP map particle manifests and embedded PCFs.
 */
struct MapParticleScanRequest {
    QStringList mapPaths;

    bool operator==(const MapParticleScanRequest& other) const = default;
};

/**
 * @brief Result DTO returned by ParticleImportService::scanMapParticlesAsync.
 */
struct MapParticleScanResultDTO {
    QStringList pcfRelativePaths;
    QStringList extraPackArchives;
    QStringList warnings;
    int scannedMapCount = 0;

    bool operator==(const MapParticleScanResultDTO& other) const = default;
};

/**
 * @brief User-level outcome DTO of a particle import and compilation operation.
 */
struct ParticleImportResult {
    bool succeeded = false;
    QStringList generatedVpcfFiles;
    QStringList compiledVpcfCFiles;
    QStringList failedPcfFiles;
    int totalConverted = 0;
    int totalCompiled = 0;
    int totalFailed = 0;
    int totalTexturesExported = 0;
    int totalTexturesReusedCs2 = 0;
    int totalModelsConverted = 0;
    int totalModelsReusedCs2 = 0;
    int totalCascadedSystems = 0;

    bool operator==(const ParticleImportResult& other) const = default;
};

} // namespace Application::Particle
