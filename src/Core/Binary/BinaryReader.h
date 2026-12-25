#pragma once

#include <QByteArray>
#include <QByteArrayView>
#include <QIODevice>
#include <QString>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <type_traits>

namespace Core::Binary {

inline std::span<const std::byte> asByteSpan(const QByteArray& bytes) noexcept
{
    return std::span<const std::byte>(
        reinterpret_cast<const std::byte*>(bytes.constData()),
        static_cast<std::size_t>(bytes.size()));
}

inline QByteArray toQByteArray(std::span<const std::byte> bytes)
{
    return QByteArray(
        reinterpret_cast<const char*>(bytes.data()),
        static_cast<qsizetype>(bytes.size()));
}

inline std::uint8_t readU8(std::span<const std::byte> data, std::size_t offset) noexcept
{
    return std::to_integer<std::uint8_t>(data[offset]);
}

inline std::uint16_t readU16LE(const std::byte* p) noexcept
{
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(p[0])) |
        (static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(p[1])) << 8U));
}

inline std::uint16_t readU16LE(std::span<const std::byte> data, std::size_t offset) noexcept
{
    return readU16LE(data.data() + offset);
}

inline std::uint16_t readU16BE(const std::byte* p) noexcept
{
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(p[0])) << 8U) |
        static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(p[1])));
}

inline std::uint32_t readU32LE(const std::byte* p) noexcept
{
    return static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(p[0])) |
           (static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(p[1])) << 8U) |
           (static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(p[2])) << 16U) |
           (static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(p[3])) << 24U);
}

inline std::uint32_t readU32LE(std::span<const std::byte> data, std::size_t offset) noexcept
{
    return readU32LE(data.data() + offset);
}

inline std::uint32_t readU32BE(const std::byte* p) noexcept
{
    return (static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(p[0])) << 24U) |
           (static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(p[1])) << 16U) |
           (static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(p[2])) << 8U) |
           static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(p[3]));
}

inline std::uint32_t readU32BE(std::span<const std::byte> data, std::size_t offset) noexcept
{
    return readU32BE(data.data() + offset);
}

inline std::int32_t readI32LE(std::span<const std::byte> data, std::size_t offset) noexcept
{
    return static_cast<std::int32_t>(readU32LE(data, offset));
}

inline std::uint64_t readU64LE(const std::byte* p) noexcept
{
    return static_cast<std::uint64_t>(readU32LE(p)) |
           (static_cast<std::uint64_t>(readU32LE(p + 4)) << 32U);
}

inline std::uint64_t readU64LE(std::span<const std::byte> data, std::size_t offset) noexcept
{
    return readU64LE(data.data() + offset);
}

inline float readF32LE(std::span<const std::byte> data, std::size_t offset) noexcept
{
    return std::bit_cast<float>(readU32LE(data, offset));
}

template <typename T>
inline bool readPod(std::span<const std::byte> data, std::size_t offset, T& out) noexcept
{
    static_assert(std::is_trivially_copyable_v<T>, "readPod requires trivially copyable type");
    if (offset > data.size() || sizeof(T) > data.size() - offset) {
        return false;
    }
    std::memcpy(&out, data.data() + offset, sizeof(T));
    return true;
}

inline QString readCString(std::span<const std::byte> data, std::size_t offset, std::size_t maxLen = 512)
{
    if (offset >= data.size()) {
        return {};
    }
    const std::size_t avail = std::min(data.size() - offset, maxLen);
    std::size_t len = 0;
    while (len < avail && data[offset + len] != std::byte{0}) {
        ++len;
    }
    return QString::fromUtf8(reinterpret_cast<const char*>(data.data() + offset), static_cast<qsizetype>(len));
}

inline QString readFixedString(std::span<const std::byte> data, std::size_t offset, std::size_t fieldSize)
{
    if (offset >= data.size()) {
        return {};
    }
    const std::size_t avail = std::min(data.size() - offset, fieldSize);
    std::size_t len = 0;
    while (len < avail && data[offset + len] != std::byte{0}) {
        ++len;
    }
    return QString::fromUtf8(reinterpret_cast<const char*>(data.data() + offset), static_cast<qsizetype>(len));
}

template <typename T>
inline bool readPod(QByteArrayView bytes, std::int64_t offset, T& out) noexcept
{
    static_assert(std::is_trivially_copyable_v<T>, "readPod requires trivially copyable type");
    if (offset < 0 || offset + static_cast<std::int64_t>(sizeof(T)) > bytes.size()) {
        return false;
    }
    std::memcpy(&out, bytes.data() + offset, sizeof(T));
    return true;
}

inline QString readCString(QByteArrayView bytes, std::int64_t offset)
{
    if (offset <= 0 || offset >= bytes.size()) {
        return {};
    }
    const char* start = bytes.data() + offset;
    const std::int64_t maxLen = bytes.size() - offset;
    const void* nul = std::memchr(start, '\0', static_cast<std::size_t>(maxLen));
    const std::int64_t len = nul ? (static_cast<const char*>(nul) - start) : maxLen;
    return QString::fromUtf8(start, static_cast<qsizetype>(len));
}

inline QString readFixedString(const char* buf, std::size_t maxLen)
{
    const void* nul = std::memchr(buf, '\0', maxLen);
    const std::size_t len = nul ? static_cast<std::size_t>(static_cast<const char*>(nul) - buf) : maxLen;
    return QString::fromUtf8(buf, static_cast<qsizetype>(len));
}

inline bool readExactFromDevice(QIODevice& device, std::byte* dst, std::size_t size)
{
    std::size_t total = 0;
    while (total < size) {
        const qint64 n = device.read(reinterpret_cast<char*>(dst + total), static_cast<qint64>(size - total));
        if (n <= 0) {
            return false;
        }
        total += static_cast<std::size_t>(n);
    }
    return true;
}

/**
 * @brief Converts an IEEE-754 binary16 (half-precision float) bit pattern to float32.
 */
inline float decodeFloat16(std::uint16_t bits) noexcept
{
    const std::uint32_t sign = static_cast<std::uint32_t>(bits & 0x8000U) << 16U;
    std::uint32_t exp = (bits >> 10U) & 0x1FU;
    std::uint32_t mant = bits & 0x03FFU;

    std::uint32_t fBits = 0;
    if (exp == 0U) {
        if (mant == 0U) {
            fBits = sign;
        } else {
            exp = 1U;
            while ((mant & 0x0400U) == 0U) {
                mant <<= 1U;
                --exp;
            }
            mant &= 0x03FFU;
            fBits = sign | ((exp + (127U - 15U)) << 23U) | (mant << 13U);
        }
    } else if (exp == 0x1FU) {
        fBits = sign | 0x7F800000U | (mant << 13U);
    } else {
        fBits = sign | ((exp + (127U - 15U)) << 23U) | (mant << 13U);
    }

    return std::bit_cast<float>(fBits);
}

/**
 * @brief Bounds-checked cursor reader over an immutable std::span<const std::byte>.
 */
class BinarySpanReader {
public:
    explicit BinarySpanReader(std::span<const std::byte> data, bool bigEndian = false) noexcept
        : m_data(data), m_bigEndian(bigEndian) {}

    std::size_t position() const noexcept { return m_pos; }

    bool setPosition(std::size_t pos) noexcept
    {
        if (m_hasError) {
            return false;
        }
        if (pos > m_data.size()) {
            fail(QStringLiteral("BinarySpanReader::setPosition out of bounds"));
            m_pos = m_data.size();
            return false;
        }
        m_pos = pos;
        return true;
    }

    bool seek(std::ptrdiff_t offset) noexcept
    {
        if (m_hasError) {
            return false;
        }
        if (offset < 0) {
            const auto absOffset = static_cast<std::size_t>(-(offset + 1)) + 1U;
            if (absOffset > m_pos) {
                fail(QStringLiteral("BinarySpanReader::seek out of bounds"));
                m_pos = m_data.size();
                return false;
            }
            m_pos -= absOffset;
            return true;
        }
        const auto posOffset = static_cast<std::size_t>(offset);
        if (posOffset > remaining()) {
            fail(QStringLiteral("BinarySpanReader::seek out of bounds"));
            m_pos = m_data.size();
            return false;
        }
        m_pos += posOffset;
        return true;
    }

    std::size_t remaining() const noexcept { return m_data.size() - m_pos; }
    bool hasRemaining() const noexcept { return !m_hasError && m_pos < m_data.size(); }
    std::size_t size() const noexcept { return m_data.size(); }
    bool isBigEndian() const noexcept { return m_bigEndian; }
    void setBigEndian(bool bigEndian) noexcept { m_bigEndian = bigEndian; }

    bool hasError() const noexcept { return m_hasError; }
    const QString& errorMessage() const noexcept { return m_errorMessage; }
    void clearError() noexcept
    {
        m_hasError = false;
        m_errorMessage.clear();
    }

    std::int8_t readInt8() noexcept { return static_cast<std::int8_t>(readUInt8()); }

    std::uint8_t readUInt8() noexcept
    {
        if (!ensureAvailable(1)) {
            return 0;
        }
        return std::to_integer<std::uint8_t>(m_data[m_pos++]);
    }

    std::int16_t readInt16() noexcept { return static_cast<std::int16_t>(readUInt16()); }

    std::uint16_t readUInt16() noexcept
    {
        if (!ensureAvailable(2)) {
            return 0;
        }
        const std::uint16_t val = m_bigEndian ? readU16BE(m_data.data() + m_pos) : readU16LE(m_data.data() + m_pos);
        m_pos += 2;
        return val;
    }

    std::int32_t readInt32() noexcept { return static_cast<std::int32_t>(readUInt32()); }

    std::uint32_t readUInt32() noexcept
    {
        if (!ensureAvailable(4)) {
            return 0;
        }
        const std::uint32_t val = m_bigEndian ? readU32BE(m_data.data() + m_pos) : readU32LE(m_data.data() + m_pos);
        m_pos += 4;
        return val;
    }

    std::int64_t readInt64() noexcept { return static_cast<std::int64_t>(readUInt64()); }

    std::uint64_t readUInt64() noexcept
    {
        if (!ensureAvailable(8)) {
            return 0;
        }
        std::uint64_t val = 0;
        if (m_bigEndian) {
            for (std::size_t i = 0; i < 8; ++i) {
                val = (val << 8U) | std::to_integer<std::uint64_t>(m_data[m_pos + i]);
            }
        } else {
            val = readU64LE(m_data.data() + m_pos);
        }
        m_pos += 8;
        return val;
    }

    float readFloat() noexcept
    {
        if (!ensureAvailable(4)) {
            return 0.0f;
        }
        return std::bit_cast<float>(readUInt32());
    }

    double readDouble() noexcept
    {
        if (!ensureAvailable(8)) {
            return 0.0;
        }
        return std::bit_cast<double>(readUInt64());
    }

    std::span<const std::byte> readBytes(std::size_t count) noexcept
    {
        if (!ensureAvailable(count)) {
            return {};
        }
        auto slice = m_data.subspan(m_pos, count);
        m_pos += count;
        return slice;
    }

    template <typename T>
    bool readPod(T& out) noexcept
    {
        static_assert(std::is_trivially_copyable_v<T>, "readPod requires trivially copyable type");
        if (!ensureAvailable(sizeof(T))) {
            return false;
        }
        std::memcpy(&out, m_data.data() + m_pos, sizeof(T));
        m_pos += sizeof(T);
        return true;
    }

    QString readStringFixed(std::size_t length)
    {
        auto bytes = readBytes(length);
        if (bytes.empty()) {
            return {};
        }
        std::size_t len = 0;
        while (len < bytes.size() && bytes[len] != std::byte{0}) {
            ++len;
        }
        return QString::fromUtf8(reinterpret_cast<const char*>(bytes.data()), static_cast<qsizetype>(len));
    }

    QString readStringNullTerminated(std::size_t maxLen = 4096)
    {
        if (m_hasError) {
            return {};
        }
        const std::size_t avail = remaining();
        const std::size_t limit = std::min(avail, maxLen);
        std::size_t len = 0;
        while (len < limit && m_data[m_pos + len] != std::byte{0}) {
            ++len;
        }
        const QString result = QString::fromUtf8(
            reinterpret_cast<const char*>(m_data.data() + m_pos),
            static_cast<qsizetype>(len));
        m_pos += len;
        if (len < limit && m_pos < m_data.size() && m_data[m_pos] == std::byte{0}) {
            ++m_pos;
        }
        return result;
    }

protected:
    void fail(const QString& message) noexcept
    {
        if (!m_hasError) {
            m_hasError = true;
            m_errorMessage = message;
        }
    }

    bool ensureAvailable(std::size_t count) noexcept
    {
        if (m_hasError) {
            return false;
        }
        if (count > remaining()) {
            fail(QStringLiteral("BinarySpanReader: unexpected end of buffer"));
            m_pos = m_data.size();
            return false;
        }
        return true;
    }

private:
    std::span<const std::byte> m_data;
    std::size_t m_pos = 0;
    bool m_bigEndian = false;
    bool m_hasError = false;
    QString m_errorMessage;
};

} // namespace Core::Binary
