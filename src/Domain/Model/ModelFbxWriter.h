#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>
#include <cstdint>

#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"
#include "Domain/Model/ModelTypes.h"

namespace Domain::Model {

/**
 * @brief Request payload for writing a render mesh (+ optional skeleton/skin/blendshapes)
 *        into a Binary FBX 7.4 (7400) file.
 */
struct FbxRenderMeshWriteRequest {
    QString meshName;
    QVector<ModelMesh> meshes;
    QStringList materialNames;
    QVector<ModelBone> bones;
    bool includeSkeleton = false;
    bool includeBlendShapes = true;
};

/**
 * @brief Summary statistics reported by ModelFbxWriter write/build operations.
 */
struct FbxWriteStats {
    qint64 byteSize = 0;
    int controlPointCount = 0;
    int triangleCount = 0;
    int hullCount = 0;
    int frameCount = 0;
    bool hasUv2 = false;
    bool hasBlendShapes = false;
};

/**
 * @brief Zero-SDK Binary FBX 7.4 (7400) writer for CS2 ModelDoc / resourcecompiler.
 *
 * Implements all empirically verified libfbxsdk / resourcecompiler invariants:
 * - Unified identity GlobalSettings (+Z Up, +X Forward, +Y Left, UnitScaleFactor = 2.54)
 * - Explicit DefaultAttributeIndex = 0 and Shading = 'T' on all Model nodes
 * - 13-byte null sentinel on all container nodes including empty 0-property blocks
 * - ByPolygonVertex / Direct LayerElementNormal (never ByControlPoint), no tangent layers
 * - Layer 0 UV0 ("map1") + optional Layer 1 UV1 ("map2")
 * - Full LimbNode + BindPose + Skin/Cluster + BlendShape/Shape support
 * - AnimationStack / AnimationLayer (Weight = 100.0) / AnimationCurve + Takes
 * - 16-byte aligned FBX 7.4 footer and zlib array compression (len >= 64)
 */
class ModelFbxWriter {
public:
    static Core::Result<QByteArray> buildRenderMeshFbx(
        const FbxRenderMeshWriteRequest& request,
        FbxWriteStats* stats = nullptr);

    static Core::Result<FbxWriteStats> writeRenderMeshFbx(
        const Core::Path::FilesystemPath& outPath,
        const FbxRenderMeshWriteRequest& request,
        const Core::Path::FilesystemPath& expectedBaseDir = {});

    static Core::Result<QByteArray> buildPhysicsFbx(
        const ModelPhysicsData& physics,
        FbxWriteStats* stats = nullptr);

    static Core::Result<FbxWriteStats> writePhysicsFbx(
        const Core::Path::FilesystemPath& outPath,
        const ModelPhysicsData& physics,
        const Core::Path::FilesystemPath& expectedBaseDir = {});

    static Core::Result<QByteArray> buildAnimationFbx(
        const QVector<ModelBone>& bones,
        const ModelSequence& sequence,
        FbxWriteStats* stats = nullptr);

    static Core::Result<FbxWriteStats> writeAnimationFbx(
        const Core::Path::FilesystemPath& outPath,
        const QVector<ModelBone>& bones,
        const ModelSequence& sequence,
        const Core::Path::FilesystemPath& expectedBaseDir = {});

    /**
     * @brief Canonical FBX Geometry node name for a physics hull.
     *
     * Matches PhysicsHullFile.import_filter.exception_list emitted by ModelVmdlWriter
     * for multi-solid ragdoll models.
     */
    static QString physicsHullGeometryName(int solidIndex, int hullIndex);
};

} // namespace Domain::Model
