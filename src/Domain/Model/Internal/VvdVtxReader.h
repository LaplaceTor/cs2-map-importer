#pragma once

#include "Core/Async/CancellationToken.h"
#include "Core/Result/Result.h"
#include "Domain/Model/ModelTypes.h"
#include <QByteArrayView>
#include <QString>
#include <QStringList>
#include <QVector>
#include <cstdint>

namespace Domain::Model::Internal {

struct MdlMeshDescriptor {
    int materialIndex = 0;
    int numVertices = 0;
    int vertexOffset = 0;
    int numFlexes = 0;
    int flexIndex = 0;
    int64_t mdlMeshByteOffset = 0;
};

struct MdlSubModelDescriptor {
    QString name;
    int numVertices = 0;
    int vertexOffset = 0; // in vertices (vertexIndex / 48)
    QVector<MdlMeshDescriptor> meshes;
};

struct MdlBodyPartDescriptor {
    QString name;
    int base = 1;
    QVector<MdlSubModelDescriptor> subModels;
};

struct VvdVtxReadOutput {
    QVector<ModelBodyPart> bodyParts;
    bool hasUv2 = false;
    QStringList warnings;
};

/**
 * @brief Reads Source 1 .vvd (v4, with Fixups + 0x04000000 UV2) and .dx90.vtx (v7, adaptive 33/35 vs 25/27)
 *        and builds spatially deduplicated CCW meshes with per-polygon-vertex normals, flipped UV0/UV1,
 *        and remapped Flex channels.
 */
class VvdVtxReader {
public:
    static Core::Result<VvdVtxReadOutput> read(
        QByteArrayView mdlBytes,
        QByteArrayView vvdBytes,
        QByteArrayView vtxBytes,
        const QVector<MdlBodyPartDescriptor>& bodyPartDescs,
        const QStringList& flexDescNames,
        int mdlFlags,
        float vertAnimFixedPointScale,
        bool importAllLods,
        bool importFlexes,
        const Core::Async::CancellationToken& token);
};

} // namespace Domain::Model::Internal
