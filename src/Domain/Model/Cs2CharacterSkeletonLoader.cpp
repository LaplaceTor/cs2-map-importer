#include "Domain/Model/Cs2CharacterSkeletonLoader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include <QCoreApplication>
#include <QHash>

#include "Core/Error/ErrorCode.h"
#include "Domain/Package/PackArchive.h"

namespace Domain::Model {

namespace {

constexpr double kPi = 3.14159265358979323846;

// ============================================================================
// Binary & Compression Helpers
// ============================================================================

template <typename T>
bool readLe(const uint8_t* data, size_t size, size_t offset, T& out) noexcept
{
    if (offset > size || size - offset < sizeof(T)) {
        return false;
    }
    std::memcpy(&out, data + offset, sizeof(T));
    return true;
}

bool decompressLz4Block(
    const uint8_t* src,
    size_t srcSize,
    size_t expectedUncompressedSize,
    std::vector<uint8_t>& dst)
{
    dst.clear();
    dst.reserve(expectedUncompressedSize);

    size_t i = 0;
    while (i < srcSize && dst.size() < expectedUncompressedSize) {
        const uint8_t token = src[i++];
        size_t litLen = static_cast<size_t>(token >> 4);
        if (litLen == 15) {
            while (i < srcSize) {
                const uint8_t b = src[i++];
                litLen += b;
                if (b != 255) {
                    break;
                }
            }
        }

        if (litLen > srcSize - i || dst.size() + litLen > expectedUncompressedSize) {
            return false;
        }
        dst.insert(dst.end(), src + i, src + i + litLen);
        i += litLen;

        if (dst.size() >= expectedUncompressedSize || i >= srcSize) {
            break;
        }

        if (srcSize - i < 2) {
            return false;
        }
        const size_t matchOffset = static_cast<size_t>(src[i]) | (static_cast<size_t>(src[i + 1]) << 8);
        i += 2;
        if (matchOffset == 0 || matchOffset > dst.size()) {
            return false;
        }

        size_t matchLen = static_cast<size_t>(token & 0x0F) + 4;
        if ((token & 0x0F) == 15) {
            while (i < srcSize) {
                const uint8_t b = src[i++];
                matchLen += b;
                if (b != 255) {
                    break;
                }
            }
        }

        if (dst.size() + matchLen > expectedUncompressedSize) {
            return false;
        }
        const size_t copyStart = dst.size() - matchOffset;
        for (size_t k = 0; k < matchLen; ++k) {
            dst.push_back(dst[copyStart + k]);
        }
    }

    return dst.size() == expectedUncompressedSize;
}

// ============================================================================
// Quaternion & Matrix Math Helpers
// ============================================================================

struct Vec3d {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct Quatd {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double w = 1.0;
};

Quatd quatNormalize(const Quatd& q) noexcept
{
    const double len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len < 1e-12) {
        return {0.0, 0.0, 0.0, 1.0};
    }
    const double inv = 1.0 / len;
    return {q.x * inv, q.y * inv, q.z * inv, q.w * inv};
}

Quatd quatMul(const Quatd& a, const Quatd& b) noexcept
{
    return {
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

Vec3d quatRotateVec(const Quatd& q, const Vec3d& v) noexcept
{
    const Quatd qv{v.x, v.y, v.z, 0.0};
    const Quatd qConj{-q.x, -q.y, -q.z, q.w};
    const Quatd r = quatMul(quatMul(q, qv), qConj);
    return {r.x, r.y, r.z};
}

void quatToRotMatrix3x3(const Quatd& qIn, double m[3][3]) noexcept
{
    const Quatd q = quatNormalize(qIn);
    const double xx = q.x * q.x;
    const double yy = q.y * q.y;
    const double zz = q.z * q.z;
    const double xy = q.x * q.y;
    const double xz = q.x * q.z;
    const double yz = q.y * q.z;
    const double wx = q.w * q.x;
    const double wy = q.w * q.y;
    const double wz = q.w * q.z;

    m[0][0] = 1.0 - 2.0 * (yy + zz);
    m[0][1] = 2.0 * (xy - wz);
    m[0][2] = 2.0 * (xz + wy);

    m[1][0] = 2.0 * (xy + wz);
    m[1][1] = 1.0 - 2.0 * (xx + zz);
    m[1][2] = 2.0 * (yz - wx);

    m[2][0] = 2.0 * (xz - wy);
    m[2][1] = 2.0 * (yz + wx);
    m[2][2] = 1.0 - 2.0 * (xx + yy);
}

std::array<float, 3> quatToEulerXyzRad(const Quatd& q) noexcept
{
    double r[3][3];
    quatToRotMatrix3x3(q, r);

    const double sy = -r[2][0];
    double rx = 0.0;
    double ry = 0.0;
    double rz = 0.0;

    if (sy >= 1.0 - 1e-6) {
        ry = kPi * 0.5;
        rx = std::atan2(r[0][1], r[1][1]);
        rz = 0.0;
    } else if (sy <= -1.0 + 1e-6) {
        ry = -kPi * 0.5;
        rx = std::atan2(-r[0][1], r[1][1]);
        rz = 0.0;
    } else {
        ry = std::asin(sy);
        rx = std::atan2(r[2][1], r[2][2]);
        rz = std::atan2(r[1][0], r[0][0]);
    }

    return {static_cast<float>(rx), static_cast<float>(ry), static_cast<float>(rz)};
}

void computeBoneDerivedFields(QVector<ModelBone>& bones)
{
    const int n = bones.size();
    std::vector<Vec3d> worldPos(static_cast<size_t>(n));
    std::vector<Quatd> worldQuat(static_cast<size_t>(n));

    for (int i = 0; i < n; ++i) {
        ModelBone& b = bones[i];
        const Quatd localQ = quatNormalize({b.quat[0], b.quat[1], b.quat[2], b.quat[3]});
        b.quat = {
            static_cast<float>(localQ.x),
            static_cast<float>(localQ.y),
            static_cast<float>(localQ.z),
            static_cast<float>(localQ.w),
        };
        b.eulerRad = quatToEulerXyzRad(localQ);

        const Vec3d localP{b.pos[0], b.pos[1], b.pos[2]};
        if (b.parentIndex >= 0 && b.parentIndex < i) {
            const Vec3d& pp = worldPos[static_cast<size_t>(b.parentIndex)];
            const Quatd& pq = worldQuat[static_cast<size_t>(b.parentIndex)];
            const Vec3d rotP = quatRotateVec(pq, localP);
            worldPos[static_cast<size_t>(i)] = {pp.x + rotP.x, pp.y + rotP.y, pp.z + rotP.z};
            worldQuat[static_cast<size_t>(i)] = quatNormalize(quatMul(pq, localQ));
        } else {
            worldPos[static_cast<size_t>(i)] = localP;
            worldQuat[static_cast<size_t>(i)] = localQ;
        }

        // Inverse world matrix (3x4 row-major): R^T and -R^T * worldPos
        double rot[3][3];
        quatToRotMatrix3x3(worldQuat[static_cast<size_t>(i)], rot);
        const Vec3d& wp = worldPos[static_cast<size_t>(i)];

        for (int row = 0; row < 3; ++row) {
            const double r0 = rot[0][row];
            const double r1 = rot[1][row];
            const double r2 = rot[2][row];
            b.poseToBone[static_cast<size_t>(row * 4 + 0)] = static_cast<float>(r0);
            b.poseToBone[static_cast<size_t>(row * 4 + 1)] = static_cast<float>(r1);
            b.poseToBone[static_cast<size_t>(row * 4 + 2)] = static_cast<float>(r2);
            b.poseToBone[static_cast<size_t>(row * 4 + 3)] =
                static_cast<float>(-(r0 * wp.x + r1 * wp.y + r2 * wp.z));
        }
    }
}

// ============================================================================
// Source 2 KV3 Binary v5 Parser (targeted m_modelSkeleton extraction)
// ============================================================================

struct RawParsedSkeleton {
    QVector<QString> boneNames;
    QVector<int> parents;
    QVector<int> flags;
    QVector<std::array<float, 3>> positions;
    QVector<std::array<float, 4>> rotations;
};

class Kv3V5SkeletonReader {
public:
    Core::Result<RawParsedSkeleton> parse(const uint8_t* blk, size_t blkSize)
    {
        if (blkSize < 120) {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "KV3 DATA block is truncated."),
                QStringLiteral("DATA block size %1 < 120 bytes").arg(blkSize));
        }

        // Magic: 05 33 56 4B ("KV3\x05")
        if (blk[0] != 0x05 || blk[1] != 0x33 || blk[2] != 0x56 || blk[3] != 0x4B) {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::NotSupported,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Unsupported KV3 binary version in DATA block."),
                QStringLiteral("Magic bytes: %1 %2 %3 %4")
                    .arg(blk[0], 2, 16, QLatin1Char('0'))
                    .arg(blk[1], 2, 16, QLatin1Char('0'))
                    .arg(blk[2], 2, 16, QLatin1Char('0'))
                    .arg(blk[3], 2, 16, QLatin1Char('0')));
        }

        uint32_t compMethod = 0;
        uint32_t cBytes = 0;
        uint32_t cInts = 0;
        uint32_t cDbls = 0;
        uint32_t typesSize = 0;
        uint32_t buf0U = 0;
        uint32_t buf0C = 0;
        uint32_t buf1U = 0;
        uint32_t buf1C = 0;
        uint32_t b1Bytes = 0;
        uint32_t b1Shorts = 0;
        uint32_t b1Ints = 0;
        uint32_t b1Dbls = 0;
        uint32_t b1Objs = 0;

        if (!readLe(blk, blkSize, 20, compMethod) ||
            !readLe(blk, blkSize, 28, cBytes) ||
            !readLe(blk, blkSize, 32, cInts) ||
            !readLe(blk, blkSize, 36, cDbls) ||
            !readLe(blk, blkSize, 40, typesSize) ||
            !readLe(blk, blkSize, 72, buf0U) ||
            !readLe(blk, blkSize, 76, buf0C) ||
            !readLe(blk, blkSize, 80, buf1U) ||
            !readLe(blk, blkSize, 84, buf1C) ||
            !readLe(blk, blkSize, 88, b1Bytes) ||
            !readLe(blk, blkSize, 92, b1Shorts) ||
            !readLe(blk, blkSize, 96, b1Ints) ||
            !readLe(blk, blkSize, 100, b1Dbls) ||
            !readLe(blk, blkSize, 108, b1Objs)) {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Failed to read KV3 v5 header."));
        }

        constexpr size_t kHeaderSize = 120;
        if (compMethod == 0) {
            if (static_cast<size_t>(buf0U) + static_cast<size_t>(buf1U) > blkSize - kHeaderSize) {
                return Core::Result<RawParsedSkeleton>::failure(
                    Core::Error::ErrorCode::CorruptedData,
                    QCoreApplication::translate("Cs2CharacterSkeletonLoader", "KV3 v5 uncompressed payload exceeds block size."));
            }
            m_d0.assign(blk + kHeaderSize, blk + kHeaderSize + buf0U);
            m_d1.assign(blk + kHeaderSize + buf0U, blk + kHeaderSize + buf0U + buf1U);
        } else if (compMethod == 1) {
            if (static_cast<size_t>(buf0C) + static_cast<size_t>(buf1C) > blkSize - kHeaderSize) {
                return Core::Result<RawParsedSkeleton>::failure(
                    Core::Error::ErrorCode::CorruptedData,
                    QCoreApplication::translate("Cs2CharacterSkeletonLoader", "KV3 v5 LZ4 payload exceeds block size."));
            }
            if (!decompressLz4Block(blk + kHeaderSize, buf0C, buf0U, m_d0) ||
                !decompressLz4Block(blk + kHeaderSize + buf0C, buf1C, buf1U, m_d1)) {
                return Core::Result<RawParsedSkeleton>::failure(
                    Core::Error::ErrorCode::CorruptedData,
                    QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Failed to decompress KV3 v5 LZ4 DATA block."));
            }
        } else {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::NotSupported,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Unsupported KV3 v5 compression method."),
                QStringLiteral("compressionMethod=%1").arg(compMethod));
        }

        // Partition Buffer 0 (strings + auxiliary arrays)
        const size_t p0Ints = (static_cast<size_t>(cBytes) + 3u) & ~size_t(3);
        const size_t p0Dbls = (p0Ints + static_cast<size_t>(cInts) * 4u + 7u) & ~size_t(7);
        if (p0Ints + static_cast<size_t>(cInts) * 4u > m_d0.size() ||
            p0Dbls + static_cast<size_t>(cDbls) * 8u > m_d0.size() ||
            cInts < 1) {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::CorruptedData,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "KV3 v5 buffer 0 layout is invalid."));
        }

        uint32_t numStrings = 0;
        readLe(m_d0.data(), m_d0.size(), p0Ints, numStrings);
        m_strings.reserve(static_cast<qsizetype>(numStrings));
        size_t sPos = 0;
        for (uint32_t s = 0; s < numStrings; ++s) {
            const void* nul = std::memchr(m_d0.data() + sPos, 0, cBytes - sPos);
            if (!nul) {
                return Core::Result<RawParsedSkeleton>::failure(
                    Core::Error::ErrorCode::CorruptedData,
                    QCoreApplication::translate("Cs2CharacterSkeletonLoader", "KV3 v5 string table is truncated."));
            }
            const size_t endPos = static_cast<const uint8_t*>(nul) - m_d0.data();
            m_strings.push_back(QString::fromUtf8(
                reinterpret_cast<const char*>(m_d0.data() + sPos),
                static_cast<qsizetype>(endPos - sPos)));
            sPos = endPos + 1;
        }

        m_auxBytes = m_d0.data() + sPos;
        m_auxBytesEnd = m_d0.data() + cBytes;
        m_auxInts = m_d0.data() + p0Ints + 4;
        m_auxIntsEnd = m_d0.data() + p0Ints + static_cast<size_t>(cInts) * 4u;
        m_auxDbls = m_d0.data() + p0Dbls;
        m_auxDblsEnd = m_d0.data() + p0Dbls + static_cast<size_t>(cDbls) * 8u;

        // Partition Buffer 1 (main object/value/type streams)
        size_t pos = 0;
        const size_t objBytes = static_cast<size_t>(b1Objs) * 4u;
        if (pos + objBytes > m_d1.size()) {
            return invalidLayout();
        }
        m_objCounts = m_d1.data() + pos;
        m_objCountsEnd = m_d1.data() + pos + objBytes;
        pos += objBytes;

        if (pos + b1Bytes > m_d1.size()) {
            return invalidLayout();
        }
        m_b1Bytes = m_d1.data() + pos;
        m_b1BytesEnd = m_d1.data() + pos + b1Bytes;
        pos += b1Bytes;

        if (b1Shorts > 0) {
            pos = (pos + 1u) & ~size_t(1);
            const size_t shortBytes = static_cast<size_t>(b1Shorts) * 2u;
            if (pos + shortBytes > m_d1.size()) {
                return invalidLayout();
            }
            m_b1Shorts = m_d1.data() + pos;
            m_b1ShortsEnd = m_d1.data() + pos + shortBytes;
            pos += shortBytes;
        }

        if (b1Ints > 0) {
            pos = (pos + 3u) & ~size_t(3);
            const size_t intBytes = static_cast<size_t>(b1Ints) * 4u;
            if (pos + intBytes > m_d1.size()) {
                return invalidLayout();
            }
            m_b1Ints = m_d1.data() + pos;
            m_b1IntsEnd = m_d1.data() + pos + intBytes;
            pos += intBytes;
        }

        if (b1Dbls > 0) {
            pos = (pos + 7u) & ~size_t(7);
            const size_t dblBytes = static_cast<size_t>(b1Dbls) * 8u;
            if (pos + dblBytes > m_d1.size()) {
                return invalidLayout();
            }
            m_b1Dbls = m_d1.data() + pos;
            m_b1DblsEnd = m_d1.data() + pos + dblBytes;
            pos += dblBytes;
        }

        if (pos + typesSize + 4u > m_d1.size()) {
            return invalidLayout();
        }
        m_types = m_d1.data() + pos;
        m_typesEnd = m_d1.data() + pos + typesSize;
        const uint8_t* trailer = m_d1.data() + pos + typesSize;
        if (trailer[0] != 0x00 || trailer[1] != 0xDD || trailer[2] != 0xEE || trailer[3] != 0xFF) {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::CorruptedData,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "KV3 v5 trailer signature mismatch."));
        }

        uint8_t rootType = 0;
        if (!readType(rootType) || rootType != 9) {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "KV3 DATA root is not an object."));
        }

        if (!parseRootObject()) {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::CorruptedData,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Failed to parse m_modelSkeleton from KV3 DATA block."));
        }

        if (!m_foundSkeleton || m_skeleton.boneNames.isEmpty()) {
            return Core::Result<RawParsedSkeleton>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "No m_modelSkeleton found in CS2 vmdl_c DATA block."));
        }

        return Core::Result<RawParsedSkeleton>::success(std::move(m_skeleton));
    }

private:
    static Core::Result<RawParsedSkeleton> invalidLayout()
    {
        return Core::Result<RawParsedSkeleton>::failure(
            Core::Error::ErrorCode::CorruptedData,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "KV3 v5 buffer 1 layout is invalid."));
    }

    bool readType(uint8_t& outType) noexcept
    {
        if (m_types >= m_typesEnd) {
            return false;
        }
        uint8_t t = *m_types++;
        if (t & 0x80) {
            t &= 0x7F;
            if (m_types >= m_typesEnd) {
                return false;
            }
            ++m_types; // skip flags byte
        }
        outType = t;
        return true;
    }

    bool readObjCount(uint32_t& out) noexcept
    {
        if (m_objCountsEnd - m_objCounts < 4) {
            return false;
        }
        std::memcpy(&out, m_objCounts, 4);
        m_objCounts += 4;
        return true;
    }

    bool readU8(bool aux, uint8_t& out) noexcept
    {
        const uint8_t*& ptr = aux ? m_auxBytes : m_b1Bytes;
        const uint8_t* end = aux ? m_auxBytesEnd : m_b1BytesEnd;
        if (ptr >= end) {
            return false;
        }
        out = *ptr++;
        return true;
    }

    bool readU16(bool aux, uint16_t& out) noexcept
    {
        if (aux) {
            return false;
        }
        if (m_b1ShortsEnd - m_b1Shorts < 2) {
            return false;
        }
        std::memcpy(&out, m_b1Shorts, 2);
        m_b1Shorts += 2;
        return true;
    }

    template <typename T>
    bool read4(bool aux, T& out) noexcept
    {
        static_assert(sizeof(T) == 4);
        const uint8_t*& ptr = aux ? m_auxInts : m_b1Ints;
        const uint8_t* end = aux ? m_auxIntsEnd : m_b1IntsEnd;
        if (end - ptr < 4) {
            return false;
        }
        std::memcpy(&out, ptr, 4);
        ptr += 4;
        return true;
    }

    template <typename T>
    bool read8(bool aux, T& out) noexcept
    {
        static_assert(sizeof(T) == 8);
        const uint8_t*& ptr = aux ? m_auxDbls : m_b1Dbls;
        const uint8_t* end = aux ? m_auxDblsEnd : m_b1DblsEnd;
        if (end - ptr < 8) {
            return false;
        }
        std::memcpy(&out, ptr, 8);
        ptr += 8;
        return true;
    }

    bool readString(bool aux, QString& out)
    {
        int32_t idx = -1;
        if (!read4(aux, idx)) {
            return false;
        }
        if (idx < 0) {
            out.clear();
            return true;
        }
        if (idx >= m_strings.size()) {
            return false;
        }
        out = m_strings[idx];
        return true;
    }

    bool readNumberAsDouble(uint8_t type, bool aux, double& out) noexcept
    {
        switch (type) {
        case 3: { int64_t v = 0; if (!read8(aux, v)) return false; out = static_cast<double>(v); return true; }
        case 4: { uint64_t v = 0; if (!read8(aux, v)) return false; out = static_cast<double>(v); return true; }
        case 5: { double v = 0.0; if (!read8(aux, v)) return false; out = v; return true; }
        case 11: { int32_t v = 0; if (!read4(aux, v)) return false; out = static_cast<double>(v); return true; }
        case 12: { uint32_t v = 0; if (!read4(aux, v)) return false; out = static_cast<double>(v); return true; }
        case 15: out = 0.0; return true;
        case 16: out = 1.0; return true;
        case 17: out = 0.0; return true;
        case 18: out = 1.0; return true;
        case 19: { float v = 0.0f; if (!read4(aux, v)) return false; out = static_cast<double>(v); return true; }
        case 20: { uint16_t u = 0; if (!readU16(aux, u)) return false; out = static_cast<double>(static_cast<int16_t>(u)); return true; }
        case 21: { uint16_t u = 0; if (!readU16(aux, u)) return false; out = static_cast<double>(u); return true; }
        case 23: { uint8_t b = 0; if (!readU8(aux, b)) return false; out = static_cast<double>(b); return true; }
        default: return false;
        }
    }

    bool skipValue(uint8_t type, bool aux, int depth)
    {
        if (depth > 64) {
            return false;
        }
        switch (type) {
        case 1: return true; // NULL
        case 2: { uint8_t b = 0; return readU8(false, b); }
        case 3:
        case 4:
        case 5: { uint64_t v = 0; return read8(aux, v); }
        case 6: { int32_t idx = 0; return read4(aux, idx); }
        case 8: { // ARRAY
            uint32_t cnt = 0;
            if (!read4(false, cnt)) return false;
            for (uint32_t i = 0; i < cnt; ++i) {
                uint8_t et = 0;
                if (!readType(et) || !skipValue(et, aux, depth + 1)) return false;
            }
            return true;
        }
        case 9: { // OBJECT
            uint32_t cnt = 0;
            if (!readObjCount(cnt)) return false;
            for (uint32_t i = 0; i < cnt; ++i) {
                int32_t kIdx = 0;
                uint8_t et = 0;
                if (!read4(false, kIdx) || !readType(et) || !skipValue(et, false, depth + 1)) return false;
            }
            return true;
        }
        case 10: { // ARRAY_TYPED
            uint32_t cnt = 0;
            uint8_t et = 0;
            if (!read4(false, cnt) || !readType(et)) return false;
            for (uint32_t i = 0; i < cnt; ++i) {
                if (!skipValue(et, aux, depth + 1)) return false;
            }
            return true;
        }
        case 11:
        case 12:
        case 19: { uint32_t v = 0; return read4(aux, v); }
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18: return true;
        case 20:
        case 21: { uint16_t v = 0; return readU16(aux, v); }
        case 23: { uint8_t b = 0; return readU8(aux, b); }
        case 24: { // ARRAY_TYPE_BYTE_LENGTH
            uint8_t cnt = 0;
            uint8_t et = 0;
            if (!readU8(false, cnt) || !readType(et)) return false;
            for (uint8_t i = 0; i < cnt; ++i) {
                if (!skipValue(et, false, depth + 1)) return false;
            }
            return true;
        }
        case 25: { // ARRAY_TYPE_AUXILIARY_BUFFER
            uint8_t cnt = 0;
            uint8_t et = 0;
            if (!readU8(false, cnt) || !readType(et)) return false;
            for (uint8_t i = 0; i < cnt; ++i) {
                if (!skipValue(et, true, depth + 1)) return false;
            }
            return true;
        }
        default:
            return false;
        }
    }

    bool readArrayHeader(uint8_t containerType, bool parentAux, uint32_t& outCount, bool& outElemAux, uint8_t& outUniformElemType, bool& outIsUniform) noexcept
    {
        outIsUniform = false;
        outUniformElemType = 0;
        if (containerType == 8) {
            outElemAux = parentAux;
            return read4(false, outCount);
        }
        if (containerType == 10) {
            outElemAux = parentAux;
            outIsUniform = true;
            return read4(false, outCount) && readType(outUniformElemType);
        }
        if (containerType == 24) {
            uint8_t c = 0;
            if (!readU8(false, c) || !readType(outUniformElemType)) return false;
            outCount = c;
            outElemAux = false;
            outIsUniform = true;
            return true;
        }
        if (containerType == 25) {
            uint8_t c = 0;
            if (!readU8(false, c) || !readType(outUniformElemType)) return false;
            outCount = c;
            outElemAux = true;
            outIsUniform = true;
            return true;
        }
        return false;
    }

    bool readStringArray(uint8_t containerType, QVector<QString>& out)
    {
        uint32_t cnt = 0;
        bool elemAux = false;
        uint8_t uniformType = 0;
        bool isUniform = false;
        if (!readArrayHeader(containerType, false, cnt, elemAux, uniformType, isUniform)) {
            return false;
        }
        out.clear();
        out.reserve(static_cast<qsizetype>(cnt));
        for (uint32_t i = 0; i < cnt; ++i) {
            uint8_t et = uniformType;
            if (!isUniform && !readType(et)) return false;
            if (et != 6) return false;
            QString s;
            if (!readString(elemAux, s)) return false;
            out.push_back(std::move(s));
        }
        return true;
    }

    bool readIntArray(uint8_t containerType, QVector<int>& out)
    {
        uint32_t cnt = 0;
        bool elemAux = false;
        uint8_t uniformType = 0;
        bool isUniform = false;
        if (!readArrayHeader(containerType, false, cnt, elemAux, uniformType, isUniform)) {
            return false;
        }
        out.clear();
        out.reserve(static_cast<qsizetype>(cnt));
        for (uint32_t i = 0; i < cnt; ++i) {
            uint8_t et = uniformType;
            if (!isUniform && !readType(et)) return false;
            double v = 0.0;
            if (!readNumberAsDouble(et, elemAux, v)) return false;
            out.push_back(static_cast<int>(std::llround(v)));
        }
        return true;
    }

    template <size_t N>
    bool readFixedFloatArray(uint8_t containerType, bool parentAux, std::array<float, N>& out)
    {
        uint32_t cnt = 0;
        bool elemAux = false;
        uint8_t uniformType = 0;
        bool isUniform = false;
        if (!readArrayHeader(containerType, parentAux, cnt, elemAux, uniformType, isUniform) || cnt != N) {
            return false;
        }
        for (size_t i = 0; i < N; ++i) {
            uint8_t et = uniformType;
            if (!isUniform && !readType(et)) return false;
            double v = 0.0;
            if (!readNumberAsDouble(et, elemAux, v)) return false;
            out[i] = static_cast<float>(v);
        }
        return true;
    }

    template <size_t N>
    bool readVecArray(uint8_t containerType, QVector<std::array<float, N>>& out)
    {
        uint32_t cnt = 0;
        bool elemAux = false;
        uint8_t uniformType = 0;
        bool isUniform = false;
        if (!readArrayHeader(containerType, false, cnt, elemAux, uniformType, isUniform)) {
            return false;
        }
        out.clear();
        out.reserve(static_cast<qsizetype>(cnt));
        for (uint32_t i = 0; i < cnt; ++i) {
            uint8_t et = uniformType;
            if (!isUniform && !readType(et)) return false;
            std::array<float, N> vec{};
            if (!readFixedFloatArray<N>(et, elemAux, vec)) return false;
            out.push_back(vec);
        }
        return true;
    }

    bool parseSkeletonObject()
    {
        uint32_t memberCount = 0;
        if (!readObjCount(memberCount)) {
            return false;
        }
        for (uint32_t i = 0; i < memberCount; ++i) {
            QString key;
            uint8_t et = 0;
            if (!readString(false, key) || !readType(et)) {
                return false;
            }
            if (key == QLatin1String("m_boneName")) {
                if (!readStringArray(et, m_skeleton.boneNames)) return false;
            } else if (key == QLatin1String("m_nParent")) {
                if (!readIntArray(et, m_skeleton.parents)) return false;
            } else if (key == QLatin1String("m_nFlag")) {
                if (!readIntArray(et, m_skeleton.flags)) return false;
            } else if (key == QLatin1String("m_bonePosParent")) {
                if (!readVecArray<3>(et, m_skeleton.positions)) return false;
            } else if (key == QLatin1String("m_boneRotParent")) {
                if (!readVecArray<4>(et, m_skeleton.rotations)) return false;
            } else {
                if (!skipValue(et, false, 1)) return false;
            }
        }
        m_foundSkeleton = true;
        return true;
    }

    bool parseRootObject()
    {
        uint32_t memberCount = 0;
        if (!readObjCount(memberCount)) {
            return false;
        }
        for (uint32_t i = 0; i < memberCount; ++i) {
            QString key;
            uint8_t et = 0;
            if (!readString(false, key) || !readType(et)) {
                return false;
            }
            if (key == QLatin1String("m_modelSkeleton") && et == 9) {
                if (!parseSkeletonObject()) {
                    return false;
                }
            } else {
                if (!skipValue(et, false, 1)) {
                    return false;
                }
            }
        }
        return true;
    }

    std::vector<uint8_t> m_d0;
    std::vector<uint8_t> m_d1;
    QVector<QString> m_strings;

    const uint8_t* m_auxBytes = nullptr;
    const uint8_t* m_auxBytesEnd = nullptr;
    const uint8_t* m_auxInts = nullptr;
    const uint8_t* m_auxIntsEnd = nullptr;
    const uint8_t* m_auxDbls = nullptr;
    const uint8_t* m_auxDblsEnd = nullptr;

    const uint8_t* m_objCounts = nullptr;
    const uint8_t* m_objCountsEnd = nullptr;
    const uint8_t* m_b1Bytes = nullptr;
    const uint8_t* m_b1BytesEnd = nullptr;
    const uint8_t* m_b1Shorts = nullptr;
    const uint8_t* m_b1ShortsEnd = nullptr;
    const uint8_t* m_b1Ints = nullptr;
    const uint8_t* m_b1IntsEnd = nullptr;
    const uint8_t* m_b1Dbls = nullptr;
    const uint8_t* m_b1DblsEnd = nullptr;
    const uint8_t* m_types = nullptr;
    const uint8_t* m_typesEnd = nullptr;

    bool m_foundSkeleton = false;
    RawParsedSkeleton m_skeleton;
};

} // namespace

// ============================================================================
// Canonical 86 Bones & Official Constraints / AnimGraph2 / NmSkeleton
// ============================================================================

const QStringList& Cs2CharacterSkeletonLoader::canonicalBoneNames()
{
    static const QStringList kNames = {
        QStringLiteral("root_motion"),
        QStringLiteral("pelvis"),
        QStringLiteral("spine_0"),
        QStringLiteral("spine_1"),
        QStringLiteral("spine_2"),
        QStringLiteral("spine_3"),
        QStringLiteral("neck_0"),
        QStringLiteral("head_0"),
        QStringLiteral("clavicle_L"),
        QStringLiteral("arm_upper_L"),
        QStringLiteral("arm_lower_L"),
        QStringLiteral("hand_L"),
        QStringLiteral("clavicle_R"),
        QStringLiteral("arm_upper_R"),
        QStringLiteral("arm_lower_R"),
        QStringLiteral("hand_R"),
        QStringLiteral("jiggle_primary"),
        QStringLiteral("leg_upper_L"),
        QStringLiteral("leg_lower_L"),
        QStringLiteral("ankle_L"),
        QStringLiteral("leg_upper_R"),
        QStringLiteral("leg_lower_R"),
        QStringLiteral("ankle_R"),
        QStringLiteral("wpnPivot"),
        QStringLiteral("wpn"),
        QStringLiteral("eyeball_l"),
        QStringLiteral("eyeball_r"),
        QStringLiteral("eye_target"),
        QStringLiteral("finger_middle_meta_L"),
        QStringLiteral("finger_middle_0_L"),
        QStringLiteral("finger_middle_1_L"),
        QStringLiteral("finger_middle_2_L"),
        QStringLiteral("finger_pinky_meta_L"),
        QStringLiteral("finger_pinky_0_L"),
        QStringLiteral("finger_pinky_1_L"),
        QStringLiteral("finger_pinky_2_L"),
        QStringLiteral("finger_index_meta_L"),
        QStringLiteral("finger_index_0_L"),
        QStringLiteral("finger_index_1_L"),
        QStringLiteral("finger_index_2_L"),
        QStringLiteral("finger_thumb_0_L"),
        QStringLiteral("finger_thumb_1_L"),
        QStringLiteral("finger_thumb_2_L"),
        QStringLiteral("finger_ring_meta_L"),
        QStringLiteral("finger_ring_0_L"),
        QStringLiteral("finger_ring_1_L"),
        QStringLiteral("finger_ring_2_L"),
        QStringLiteral("arm_lower_L_TWIST"),
        QStringLiteral("arm_lower_L_TWIST1"),
        QStringLiteral("arm_upper_L_TWIST"),
        QStringLiteral("arm_upper_L_TWIST1"),
        QStringLiteral("finger_middle_meta_R"),
        QStringLiteral("finger_middle_0_R"),
        QStringLiteral("finger_middle_1_R"),
        QStringLiteral("finger_middle_2_R"),
        QStringLiteral("finger_pinky_meta_R"),
        QStringLiteral("finger_pinky_0_R"),
        QStringLiteral("finger_pinky_1_R"),
        QStringLiteral("finger_pinky_2_R"),
        QStringLiteral("finger_index_meta_R"),
        QStringLiteral("finger_index_0_R"),
        QStringLiteral("finger_index_1_R"),
        QStringLiteral("finger_index_2_R"),
        QStringLiteral("finger_thumb_0_R"),
        QStringLiteral("finger_thumb_1_R"),
        QStringLiteral("finger_thumb_2_R"),
        QStringLiteral("finger_ring_meta_R"),
        QStringLiteral("finger_ring_0_R"),
        QStringLiteral("finger_ring_1_R"),
        QStringLiteral("finger_ring_2_R"),
        QStringLiteral("arm_lower_R_TWIST"),
        QStringLiteral("arm_lower_R_TWIST1"),
        QStringLiteral("arm_upper_R_TWIST"),
        QStringLiteral("arm_upper_R_TWIST1"),
        QStringLiteral("ball_L"),
        QStringLiteral("leg_upper_L_TWIST"),
        QStringLiteral("leg_upper_L_TWIST1"),
        QStringLiteral("ball_R"),
        QStringLiteral("leg_upper_R_TWIST"),
        QStringLiteral("leg_upper_R_TWIST1"),
        QStringLiteral("head_0_TWIST"),
        QStringLiteral("scapula_L"),
        QStringLiteral("scapula_R"),
        QStringLiteral("scap_AIMUP"),
        QStringLiteral("scap_R_AIMAT"),
        QStringLiteral("scap_L_AIMAT"),
    };
    return kNames;
}

QVector<ModelBoneConstraint> Cs2CharacterSkeletonLoader::officialConstraints()
{
    QVector<ModelBoneConstraint> list;
    list.reserve(16);

    auto addTiltTwist = [&](const QString& name, const QString& slave, const QString& target, float weight) {
        ModelBoneConstraint c;
        c.kind = ModelBoneConstraintKind::TiltTwist;
        c.name = name;
        c.constrainedBone = slave;
        c.parentBone = target;
        c.weight = weight;
        c.tiltAxis = 0;
        c.twistAxis = 0;
        list.push_back(std::move(c));
    };

    // Head twist + midpoint constraint
    addTiltTwist(QStringLiteral("cs2_twist_head_0"), QStringLiteral("head_0_TWIST"), QStringLiteral("head_0"), 0.5f);
    {
        ModelBoneConstraint pt;
        pt.kind = ModelBoneConstraintKind::Point;
        pt.name = QStringLiteral("cs2_point_head_0_twist");
        pt.constrainedBone = QStringLiteral("head_0_TWIST");
        pt.parentBone = QStringLiteral("neck_0");
        pt.weight = 0.5f;
        pt.secondaryParentBone = QStringLiteral("head_0");
        pt.secondaryWeight = 0.5f;
        list.push_back(std::move(pt));
    }

    // Forearm twist (L/R)
    addTiltTwist(QStringLiteral("cs2_twist_arm_lower_L"), QStringLiteral("arm_lower_L_TWIST"), QStringLiteral("hand_L"), 0.5f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_lower_L1"), QStringLiteral("arm_lower_L_TWIST1"), QStringLiteral("hand_L"), 1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_lower_R"), QStringLiteral("arm_lower_R_TWIST"), QStringLiteral("hand_R"), 0.5f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_lower_R1"), QStringLiteral("arm_lower_R_TWIST1"), QStringLiteral("hand_R"), 1.0f);

    // Upper arm twist (L/R)
    addTiltTwist(QStringLiteral("cs2_twist_arm_upper_L"), QStringLiteral("arm_upper_L_TWIST"), QStringLiteral("arm_upper_L"), -1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_upper_L1"), QStringLiteral("arm_upper_L_TWIST1"), QStringLiteral("arm_upper_L"), -0.5f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_upper_R"), QStringLiteral("arm_upper_R_TWIST"), QStringLiteral("arm_upper_R"), -1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_upper_R1"), QStringLiteral("arm_upper_R_TWIST1"), QStringLiteral("arm_upper_R"), -0.5f);

    // Upper leg twist (L/R)
    addTiltTwist(QStringLiteral("cs2_twist_leg_upper_L"), QStringLiteral("leg_upper_L_TWIST"), QStringLiteral("leg_upper_L"), -1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_leg_upper_L1"), QStringLiteral("leg_upper_L_TWIST1"), QStringLiteral("leg_upper_L"), -0.5f);
    addTiltTwist(QStringLiteral("cs2_twist_leg_upper_R"), QStringLiteral("leg_upper_R_TWIST"), QStringLiteral("leg_upper_R"), -1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_leg_upper_R1"), QStringLiteral("leg_upper_R_TWIST1"), QStringLiteral("leg_upper_R"), -0.5f);

    // Scapula aim constraints (L/R)
    {
        ModelBoneConstraint aimL;
        aimL.kind = ModelBoneConstraintKind::Aim;
        aimL.name = QStringLiteral("cs2_aim_scapula_L");
        aimL.constrainedBone = QStringLiteral("scapula_L");
        aimL.parentBone = QStringLiteral("scap_L_AIMAT");
        aimL.secondaryParentBone = QStringLiteral("scap_AIMUP");
        aimL.weight = 1.0f;
        aimL.aimUpVector = {0.0f, 0.0f, 1.0f};
        aimL.aimForwardVector = {1.0f, 0.0f, 0.0f};
        list.push_back(std::move(aimL));
    }
    {
        ModelBoneConstraint aimR;
        aimR.kind = ModelBoneConstraintKind::Aim;
        aimR.name = QStringLiteral("cs2_aim_scapula_R");
        aimR.constrainedBone = QStringLiteral("scapula_R");
        aimR.parentBone = QStringLiteral("scap_R_AIMAT");
        aimR.secondaryParentBone = QStringLiteral("scap_AIMUP");
        aimR.weight = 1.0f;
        aimR.aimUpVector = {0.0f, 0.0f, -1.0f};
        aimR.aimForwardVector = {1.0f, 0.0f, 0.0f};
        list.push_back(std::move(aimR));
    }

    return list;
}

QVector<ModelAnimGraph2Binding> Cs2CharacterSkeletonLoader::officialAnimGraphs()
{
    return {
        {QStringLiteral(""), QStringLiteral("animation/graphs/worldmodel/worldmodel.vnmgraph")},
        {QStringLiteral("worldmodel"), QStringLiteral("animation/graphs/worldmodel/worldmodel.vnmgraph")},
        {QStringLiteral("uimodel"), QStringLiteral("animation/graphs/ui/uimodel.vnmgraph")},
        {QStringLiteral("hudmodel"), QStringLiteral("animation/graphs/viewmodel/viewmodel.vnmgraph")},
    };
}

QVector<ModelNmSkeletonBinding> Cs2CharacterSkeletonLoader::officialNmSkeletons()
{
    return {
        {QStringLiteral("animation/skeletons/characters/worldmodel.vnmskel"), false},
    };
}

// ============================================================================
// Public Loader Entry Points
// ============================================================================

Core::Result<Cs2OfficialSkeleton> Cs2CharacterSkeletonLoader::parseVmdlC(
    QByteArrayView vmdlCBytes,
    const QString& sourceLabel)
{
    const auto* data = reinterpret_cast<const uint8_t*>(vmdlCBytes.data());
    const size_t size = static_cast<size_t>(vmdlCBytes.size());

    if (size < 16) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 vmdl_c file is too small."),
            sourceLabel);
    }

    uint32_t fileSize = 0;
    uint16_t hdrVer = 0;
    uint16_t resVer = 0;
    uint32_t blockOff = 0;
    uint32_t blockCnt = 0;
    readLe(data, size, 0, fileSize);
    readLe(data, size, 4, hdrVer);
    readLe(data, size, 6, resVer);
    readLe(data, size, 8, blockOff);
    readLe(data, size, 12, blockCnt);
    Q_UNUSED(fileSize);
    Q_UNUSED(hdrVer);
    Q_UNUSED(resVer);

    const size_t tableStart = 8u + static_cast<size_t>(blockOff);
    if (blockCnt == 0 || tableStart > size || static_cast<size_t>(blockCnt) * 12u > size - tableStart) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Invalid Source 2 resource block table in vmdl_c."),
            sourceLabel);
    }

    size_t dataBlockAbs = 0;
    uint32_t dataBlockSize = 0;
    bool foundData = false;
    for (uint32_t i = 0; i < blockCnt; ++i) {
        const size_t entryPos = tableStart + static_cast<size_t>(i) * 12u;
        if (std::memcmp(data + entryPos, "DATA", 4) == 0) {
            uint32_t relOff = 0;
            readLe(data, size, entryPos + 4u, relOff);
            readLe(data, size, entryPos + 8u, dataBlockSize);
            dataBlockAbs = entryPos + 4u + static_cast<size_t>(relOff);
            foundData = true;
            break;
        }
    }

    if (!foundData || dataBlockAbs > size || dataBlockSize > size - dataBlockAbs) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Missing or out-of-bounds DATA block in CS2 vmdl_c."),
            sourceLabel);
    }

    Kv3V5SkeletonReader reader;
    auto parsedRes = reader.parse(data + dataBlockAbs, dataBlockSize);
    if (!parsedRes.isSuccess()) {
        return Core::Result<Cs2OfficialSkeleton>::failure(parsedRes.error());
    }

    const RawParsedSkeleton& raw = parsedRes.value();
    const qsizetype rawCount = raw.boneNames.size();
    if (raw.parents.size() != rawCount ||
        raw.positions.size() != rawCount ||
        raw.rotations.size() != rawCount) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::CorruptedData,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Inconsistent bone array lengths in CS2 m_modelSkeleton."),
            sourceLabel);
    }

    // Index raw bones by exact name (and lowercase fallback)
    QHash<QString, int> exactToRaw;
    QHash<QString, int> lowerToRaw;
    exactToRaw.reserve(rawCount);
    lowerToRaw.reserve(rawCount);
    for (int i = 0; i < rawCount; ++i) {
        exactToRaw.insert(raw.boneNames[i], i);
        lowerToRaw.insert(raw.boneNames[i].toLower(), i);
    }

    // Build canonical 86-bone list in exact canonical topological order
    const QStringList& canonical = canonicalBoneNames();
    QHash<int, int> rawToCanonical;
    rawToCanonical.reserve(canonical.size());

    QVector<int> canonicalToRaw;
    canonicalToRaw.reserve(canonical.size());

    for (int cIdx = 0; cIdx < canonical.size(); ++cIdx) {
        const QString& cname = canonical[cIdx];
        int rIdx = -1;
        if (const auto it = exactToRaw.constFind(cname); it != exactToRaw.constEnd()) {
            rIdx = it.value();
        } else if (const auto lit = lowerToRaw.constFind(cname.toLower()); lit != lowerToRaw.constEnd()) {
            rIdx = lit.value();
        } else {
            return Core::Result<Cs2OfficialSkeleton>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 agent skeleton is missing canonical bone '%1'.").arg(cname),
                sourceLabel);
        }
        rawToCanonical.insert(rIdx, cIdx);
        canonicalToRaw.push_back(rIdx);
    }

    Cs2OfficialSkeleton out;
    out.sourceVmdlPath = sourceLabel;
    out.bones.reserve(canonical.size());

    for (int cIdx = 0; cIdx < canonical.size(); ++cIdx) {
        const int rIdx = canonicalToRaw[cIdx];
        int parentCanonical = -1;
        int walk = raw.parents[rIdx];
        int safety = 0;
        while (walk >= 0 && walk < rawCount && safety < rawCount) {
            auto pIt = rawToCanonical.constFind(walk);
            if (pIt != rawToCanonical.constEnd()) {
                parentCanonical = pIt.value();
                break;
            }
            walk = raw.parents[walk];
            ++safety;
        }

        ModelBone bone;
        bone.name = canonical[cIdx];
        bone.parentIndex = parentCanonical;
        bone.pos = raw.positions[rIdx];
        bone.quat = raw.rotations[rIdx];
        bone.flags = (rIdx < raw.flags.size()) ? raw.flags[rIdx] : 0;
        bone.doNotDiscard = true;
        bone.isOfficialCs2Bone = true;
        out.bones.push_back(std::move(bone));
    }

    computeBoneDerivedFields(out.bones);
    out.constraints = officialConstraints();
    out.animGraphs = officialAnimGraphs();
    out.nmSkeletons = officialNmSkeletons();

    return Core::Result<Cs2OfficialSkeleton>::success(std::move(out));
}

Core::Result<Cs2OfficialSkeleton> Cs2CharacterSkeletonLoader::loadFromVpk(
    const Core::Path::FilesystemPath& pak01DirVpkPath,
    Domain::Package::PackArchivePool* archivePool,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<Cs2OfficialSkeleton>::cancelled();
    }
    if (pak01DirVpkPath.isEmpty()) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 pak01_dir.vpk path is empty."));
    }

    std::shared_ptr<Domain::Package::PackArchive> archive;
    if (archivePool != nullptr) {
        auto poolRes = archivePool->getOrOpen(pak01DirVpkPath, token);
        if (!poolRes.isSuccess()) {
            return Core::Result<Cs2OfficialSkeleton>::failure(poolRes.error());
        }
        archive = poolRes.value();
    } else {
        auto openRes = Domain::Package::PackArchive::open(pak01DirVpkPath, token);
        if (!openRes.isSuccess()) {
            return Core::Result<Cs2OfficialSkeleton>::failure(openRes.error());
        }
        archive = std::make_shared<Domain::Package::PackArchive>(std::move(openRes.value()));
    }

    static const QStringList kCandidateEntries = {
        QStringLiteral("agents/models/tm_phoenix/tm_phoenix.vmdl_c"),
        QStringLiteral("agents/models/ctm_diver/ctm_diver_varianta.vmdl_c"),
        QStringLiteral("agents/models/ctm_diver_varianta/ctm_diver_varianta.vmdl_c"),
        QStringLiteral("agents/models/ctm_sas/ctm_sas.vmdl_c"),
        QStringLiteral("agents/models/ctm_fbi/ctm_fbi.vmdl_c"),
    };

    QString lastFailureDetails;
    for (const QString& entry : kCandidateEntries) {
        if (token.isCancelled()) {
            return Core::Result<Cs2OfficialSkeleton>::cancelled();
        }
        auto hasRes = archive->hasEntry(entry, token);
        if (!hasRes.isSuccess() || !hasRes.value()) {
            continue;
        }
        auto readRes = archive->readEntry(entry);
        if (!readRes.isSuccess()) {
            lastFailureDetails = readRes.details();
            continue;
        }
        const std::vector<std::byte>& bytes = readRes.value();
        QByteArrayView view(reinterpret_cast<const char*>(bytes.data()), static_cast<qsizetype>(bytes.size()));
        auto parseRes = parseVmdlC(view, entry);
        if (parseRes.isSuccess()) {
            return parseRes;
        }
        lastFailureDetails = parseRes.details().isEmpty() ? parseRes.message() : parseRes.details();
    }

    return Core::Result<Cs2OfficialSkeleton>::failure(
        Core::Error::ErrorCode::EntryNotFound,
        QCoreApplication::translate(
            "Cs2CharacterSkeletonLoader",
            "Could not load an official CS2 character agent skeleton from pak01_dir.vpk."),
        lastFailureDetails.isEmpty() ? pak01DirVpkPath.toString() : lastFailureDetails);
}

Core::Result<Cs2OfficialSkeleton> Cs2CharacterSkeletonLoader::loadFromCs2GameDir(
    const Core::Path::FilesystemPath& cs2GameDir,
    Domain::Package::PackArchivePool* archivePool,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<Cs2OfficialSkeleton>::cancelled();
    }
    if (cs2GameDir.isEmpty()) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 game directory path is empty."));
    }

    // Support both <cs2>/game/csgo and <cs2>/game
    const auto directVpk = cs2GameDir.resolveBelow(QStringLiteral("pak01_dir.vpk"));
    if (directVpk.has_value() && directVpk->exists()) {
        return loadFromVpk(*directVpk, archivePool, token);
    }

    const auto nestedVpk = cs2GameDir.resolveBelow(QStringLiteral("csgo/pak01_dir.vpk"));
    if (nestedVpk.has_value() && nestedVpk->exists()) {
        return loadFromVpk(*nestedVpk, archivePool, token);
    }

    return Core::Result<Cs2OfficialSkeleton>::failure(
        Core::Error::ErrorCode::FileNotFound,
        QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 pak01_dir.vpk was not found in the CS2 game directory."),
        cs2GameDir.toString());
}

} // namespace Domain::Model
