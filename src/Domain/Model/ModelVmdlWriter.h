#pragma once

#include <QString>
#include <QVector>

#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"
#include "Domain/Model/ModelConvertConfig.h"
#include "Domain/Model/ModelTypes.h"

namespace Domain::Model {

/**
 * @brief Render mesh FBX reference entry for ModelDoc RenderMeshList / BodyGroupList / LODGroupList.
 */
struct VmdlRenderMeshEntry {
    QString name;
    QString relativeFbxPath; // Relative to addon content dir, without leading slash
    int bodyPartIndex = 0;
    int subModelIndex = 0;
    int lodIndex = 0;
    float switchThreshold = 0.0f;
};

/**
 * @brief Animation FBX reference entry for ModelDoc AnimationList.
 */
struct VmdlAnimEntry {
    QString name;
    QString relativeFbxPath; // Relative to addon content dir, without leading slash
    int sequenceIndex = -1;  // Index into ModelAsset::sequences
};

/**
 * @brief Material remap pair (from FBX material name -> target CS2 .vmat path).
 */
struct VmdlMaterialRemap {
    QString from;
    QString to;
};

/**
 * @brief Additional skin family entry for MaterialGroupList.
 */
struct VmdlMaterialGroup {
    QString name;
    QVector<VmdlMaterialRemap> remaps;
};

/**
 * @brief Input descriptor for generating a CS2 format:modeldoc41 .vmdl document.
 */
struct VmdlWriteRequest {
    const ModelAsset* asset = nullptr;
    ModelConvertConfig config;

    QVector<VmdlMaterialRemap> defaultMaterialRemaps;
    QString globalDefaultMaterial;
    QVector<VmdlMaterialGroup> extraMaterialGroups;

    QVector<VmdlRenderMeshEntry> renderMeshes;
    QString physicsFbxPath; // Relative to addon content dir, without leading slash; empty if none
    QVector<VmdlAnimEntry> animations;
};

/**
 * @brief Generates CS2 format:modeldoc41 KV3 .vmdl files from ModelAsset IR.
 */
class ModelVmdlWriter {
public:
    static Core::Result<QString> buildVmdlText(const VmdlWriteRequest& request);

    static Core::Result<void> writeVmdl(
        const Core::Path::FilesystemPath& outPath,
        const VmdlWriteRequest& request,
        const Core::Path::FilesystemPath& expectedBaseDir = {});
};

} // namespace Domain::Model
