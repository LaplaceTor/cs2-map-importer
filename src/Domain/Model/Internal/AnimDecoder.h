#pragma once

#include "Core/Async/CancellationToken.h"
#include "Domain/Model/Internal/MdlStructs.h"
#include "Domain/Model/ModelTypes.h"
#include <QByteArrayView>
#include <QStringList>
#include <QVector>
#include <array>
#include <cstdint>

namespace Domain::Model::Internal {

/**
 * @brief Source 1 animation track & compressed primitive decoder
 *        (Quaternion48/64, Vector48, float16, RLE mstudioanimvalue_t, multi-section & .ani blocks).
 */
class AnimDecoder {
public:
    static float decodeFloat16(uint16_t bits) noexcept;
    static std::array<float, 4> decodeQuat48(const uint8_t* raw6) noexcept;
    static std::array<float, 4> decodeQuat64(const uint8_t* raw8) noexcept;
    static std::array<float, 3> decodeVector48(const uint8_t* raw6) noexcept;

    static std::array<float, 4> eulerXyzRadToQuat(float rx, float ry, float rz) noexcept;
    static std::array<float, 3> quatToEulerXyzDeg(const std::array<float, 4>& q) noexcept;
    static std::array<float, 3> mat3x4ToEulerXyzDeg(const float m[12]) noexcept;

    /**
     * @brief Decodes all sequences from an MDL (and optional external .ani buffer).
     *        If targetSkeleton is non-empty, tracks are remapped by bone name onto targetSkeleton.
     */
    static QVector<ModelSequence> decodeSequences(
        QByteArrayView mdlBytes,
        QByteArrayView aniBytes,
        const StudioHdr& hdr,
        const QVector<ModelBone>& sourceBones,
        const QVector<ModelBone>* targetSkeleton,
        bool markFromIncludeModel,
        QStringList& warnings,
        const Core::Async::CancellationToken& token);
};

} // namespace Domain::Model::Internal
