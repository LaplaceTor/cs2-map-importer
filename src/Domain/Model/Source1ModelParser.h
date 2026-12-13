#pragma once

#include "Core/Async/CancellationToken.h"
#include "Core/Result/Result.h"
#include "Domain/Model/ModelConvertConfig.h"
#include "Domain/Model/ModelTypes.h"
#include <QByteArrayView>
#include <QString>
#include <QVector>

namespace Domain::Model {

/**
 * @brief In-memory binary buffers for a Source 1 model and its companion files.
 */
struct RawModelInputs {
    QByteArrayView mdlBytes;
    QByteArrayView vvdBytes;
    QByteArrayView vtxBytes;
    QByteArrayView phyBytes;
    QByteArrayView aniBytes;
    QString sourceDisplayPath;
};

/**
 * @brief Pure C++20 in-process Source 1 model binary parser (.mdl/.vvd/.dx90.vtx/.phy/.ani).
 */
class Source1ModelParser {
public:
    /**
     * @brief Fast zero-allocation probe extracting the canonical normalized "models/..." path
     *        from studiohdr_t.name (and studiohdr2_t.szNameIndex when present).
     */
    static Core::Result<QString> probeCanonicalModelPath(QByteArrayView mdlBytes);

    /**
     * @brief Parses a complete Source 1 model into the ModelAsset intermediate representation.
     */
    static Core::Result<ModelAsset> parse(
        const RawModelInputs& inputs,
        const ModelConvertConfig& config = {},
        const Core::Async::CancellationToken& token = {});

    /**
     * @brief Parses animations from an external $includemodel (.mdl + optional .ani)
     *        and remaps tracks by bone name onto targetSkeleton.
     */
    static Core::Result<QVector<ModelSequence>> parseExternalIncludeAnimations(
        QByteArrayView includeMdlBytes,
        QByteArrayView includeAniBytes,
        const QVector<ModelBone>& targetSkeleton,
        const Core::Async::CancellationToken& token = {});
};

} // namespace Domain::Model
