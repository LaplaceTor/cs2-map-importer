#pragma once

#include <QCoreApplication>
#include <QString>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

#include <QtZlib/zlib.h>
#ifdef crc32
#undef crc32
#endif

#include "Core/Error/ErrorCode.h"
#include "Core/Result/Result.h"

namespace Domain::Package::Internal {

struct ZlibInflateGuard {
    z_stream stream{};
    bool initialized = false;

    ~ZlibInflateGuard() noexcept
    {
        if (initialized) {
            inflateEnd(&stream);
        }
    }
};

/**
 * @brief Inflates a compressed buffer with known exact uncompressed size.
 * @param windowBits Use -MAX_WBITS for raw Deflate (ZIP), MAX_WBITS for zlib-wrapped streams (VTF AXC).
 */
inline Core::Result<std::vector<std::byte>> inflateExact(
    std::span<const std::byte> compressed,
    std::uint64_t expectedUncompressedSize,
    int windowBits,
    const QString& diagnosticContext)
{
    if (expectedUncompressedSize == 0 && compressed.empty()) {
        return Core::Result<std::vector<std::byte>>::success(std::vector<std::byte>{});
    }
    if (compressed.size() > (std::numeric_limits<uInt>::max)() ||
        expectedUncompressedSize > (std::numeric_limits<uInt>::max)()) {
        return Core::Result<std::vector<std::byte>>::failure(
            Core::Error::ErrorCode::CorruptedData,
            QCoreApplication::translate("ZlibHelper", "Compressed or uncompressed stream exceeds maximum supported size"),
            diagnosticContext);
    }

    std::vector<std::byte> out;
    std::byte zeroByteScratch{0};
    Bytef* outPtr = nullptr;
    uInt outAvail = 0;

    if (expectedUncompressedSize > 0) {
        out.resize(static_cast<std::size_t>(expectedUncompressedSize));
        outPtr = reinterpret_cast<Bytef*>(out.data());
        outAvail = static_cast<uInt>(out.size());
    } else {
        outPtr = reinterpret_cast<Bytef*>(&zeroByteScratch);
        outAvail = 1;
    }

    ZlibInflateGuard guard;
    guard.stream.next_in = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(compressed.data()));
    guard.stream.avail_in = static_cast<uInt>(compressed.size());
    guard.stream.next_out = outPtr;
    guard.stream.avail_out = outAvail;

    if (inflateInit2(&guard.stream, windowBits) != Z_OK) {
        return Core::Result<std::vector<std::byte>>::failure(
            Core::Error::ErrorCode::CorruptedData,
            QCoreApplication::translate("ZlibHelper", "Failed to initialize zlib/deflate decoder"),
            diagnosticContext);
    }
    guard.initialized = true;

    const int ret = inflate(&guard.stream, Z_FINISH);
    if (ret != Z_STREAM_END || guard.stream.total_out != expectedUncompressedSize) {
        return Core::Result<std::vector<std::byte>>::failure(
            Core::Error::ErrorCode::CorruptedData,
            QCoreApplication::translate("ZlibHelper", "Decompression failed or output size mismatch"),
            diagnosticContext);
    }

    return Core::Result<std::vector<std::byte>>::success(std::move(out));
}

} // namespace Domain::Package::Internal
