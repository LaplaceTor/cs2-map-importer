#pragma once

#include <QCoreApplication>
#include <QIODevice>
#include <QString>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

#include "Core/Binary/BinaryReader.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Result/Result.h"

namespace Domain::Package::Internal {

inline constexpr std::uint32_t kVbspMagicLE = 0x50534256U; // "VBSP" little-endian
inline constexpr std::size_t kBspHeaderLumpCount = 64;
inline constexpr std::size_t kBspLumpRecordBytes = 16;
inline constexpr std::uint32_t kContagionBspVersion = 27;
inline constexpr std::uint32_t kL4d2BspVersion = 21;
inline constexpr std::uint32_t kMaxNormalBspHeaderEndOffset = 1024;

struct BspLumpDirectoryEntry {
    std::uint32_t offset = 0;
    std::uint32_t length = 0;
    std::uint32_t version = 0;
    std::uint32_t uncompressedLength = 0;
};

struct ParsedBspHeader {
    std::uint32_t version = 0;
    bool isL4d2Layout = false;
    std::array<BspLumpDirectoryEntry, kBspHeaderLumpCount> lumps{};
};

/**
 * @brief Lightweight streaming reader for little-endian VBSP header and 64-lump directory
 *        (handling Contagion v27 extra header word and L4D2 v21 transposed lump fields).
 */
inline Core::Result<ParsedBspHeader> readLittleEndianBspHeader(
    QIODevice& device,
    const QString& sourceContext)
{
    std::array<std::byte, 8> prefixBytes{};
    if (!Core::Binary::readExactFromDevice(device, prefixBytes.data(), prefixBytes.size())) {
        return Core::Result<ParsedBspHeader>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("BspHeader", "BSP file header is truncated"),
            sourceContext);
    }

    const std::uint32_t signature = Core::Binary::readU32LE(prefixBytes, 0);
    if (signature != kVbspMagicLE) {
        return Core::Result<ParsedBspHeader>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("BspHeader", "Invalid VBSP signature"),
            sourceContext);
    }

    ParsedBspHeader header;
    header.version = Core::Binary::readU32LE(prefixBytes, 4);
    if (header.version == kContagionBspVersion) {
        std::array<std::byte, 4> contagionSkip{};
        if (!Core::Binary::readExactFromDevice(device, contagionSkip.data(), contagionSkip.size())) {
            return Core::Result<ParsedBspHeader>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("BspHeader", "BSP file header is truncated"),
                sourceContext);
        }
    }

    std::array<std::byte, kBspHeaderLumpCount * kBspLumpRecordBytes> lumpTableBytes{};
    if (!Core::Binary::readExactFromDevice(device, lumpTableBytes.data(), lumpTableBytes.size())) {
        return Core::Result<ParsedBspHeader>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("BspHeader", "BSP lump directory is truncated"),
            sourceContext);
    }

    for (std::size_t i = 0; i < kBspHeaderLumpCount; ++i) {
        const std::size_t base = i * kBspLumpRecordBytes;
        header.lumps[i].offset = Core::Binary::readU32LE(lumpTableBytes, base);
        header.lumps[i].length = Core::Binary::readU32LE(lumpTableBytes, base + 4);
        header.lumps[i].version = Core::Binary::readU32LE(lumpTableBytes, base + 8);
        header.lumps[i].uncompressedLength = Core::Binary::readU32LE(lumpTableBytes, base + 12);
    }

    if (header.version == kL4d2BspVersion) {
        const bool l4d2 = std::all_of(header.lumps.begin(), header.lumps.end(), [](const BspLumpDirectoryEntry& lump) {
            return lump.offset <= kMaxNormalBspHeaderEndOffset;
        });
        if (l4d2) {
            header.isL4d2Layout = true;
            for (auto& lump : header.lumps) {
                const std::uint32_t oldOffset = lump.offset;
                const std::uint32_t oldLength = lump.length;
                const std::uint32_t oldVersion = lump.version;
                lump.offset = oldLength;
                lump.length = oldVersion;
                lump.version = oldOffset;
            }
        }
    }

    return Core::Result<ParsedBspHeader>::success(header);
}

} // namespace Domain::Package::Internal
