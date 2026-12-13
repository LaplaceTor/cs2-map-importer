#include "Domain/Particle/DmxBinaryReader.h"

#include <QCoreApplication>
#include <QRegularExpression>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <utility>

#include "Core/Error/ErrorCode.h"

namespace Domain::Particle {

namespace {

constexpr std::size_t kMaxHeaderScanBytes = 512;
constexpr int kMinSupportedEncodingVersion = 1;
constexpr int kMaxSupportedEncodingVersion = 5;
constexpr double kTimeTicksPerSecond = 10000.0;

class ByteCursor {
public:
    explicit ByteCursor(std::span<const std::byte> data, QString virtualFileName)
        : m_data(data)
        , m_virtualFileName(std::move(virtualFileName))
    {
    }

    std::size_t offset() const noexcept { return m_offset; }
    std::size_t remaining() const noexcept { return m_data.size() - m_offset; }

    QString formatDetails(const QString& detail) const
    {
        if (m_virtualFileName.isEmpty()) {
            return QStringLiteral("Offset %1: %2").arg(m_offset).arg(detail);
        }
        return QStringLiteral("%1 (offset %2): %3").arg(m_virtualFileName).arg(m_offset).arg(detail);
    }

    bool readBytes(std::byte* out, std::size_t count) noexcept
    {
        if (count > remaining()) {
            return false;
        }
        if (count > 0) {
            std::memcpy(out, m_data.data() + m_offset, count);
            m_offset += count;
        }
        return true;
    }

    bool readU8(std::uint8_t& out) noexcept
    {
        if (remaining() < 1) {
            return false;
        }
        out = std::to_integer<std::uint8_t>(m_data[m_offset]);
        ++m_offset;
        return true;
    }

    bool readU16(std::uint16_t& out) noexcept
    {
        std::byte buf[2];
        if (!readBytes(buf, 2)) {
            return false;
        }
        const auto b0 = static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(buf[0]));
        const auto b1 = static_cast<std::uint16_t>(std::to_integer<std::uint8_t>(buf[1]));
        out = static_cast<std::uint16_t>(b0 | (b1 << 8));
        return true;
    }

    bool readU32(std::uint32_t& out) noexcept
    {
        std::byte buf[4];
        if (!readBytes(buf, 4)) {
            return false;
        }
        const auto b0 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(buf[0]));
        const auto b1 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(buf[1]));
        const auto b2 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(buf[2]));
        const auto b3 = static_cast<std::uint32_t>(std::to_integer<std::uint8_t>(buf[3]));
        out = b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);
        return true;
    }

    bool readI32(std::int32_t& out) noexcept
    {
        std::uint32_t raw = 0;
        if (!readU32(raw)) {
            return false;
        }
        std::memcpy(&out, &raw, sizeof(out));
        return true;
    }

    bool readFloat(float& out) noexcept
    {
        std::uint32_t raw = 0;
        if (!readU32(raw)) {
            return false;
        }
        std::memcpy(&out, &raw, sizeof(out));
        return true;
    }

    bool readCStr(QString& out, std::size_t maxLen = std::numeric_limits<std::size_t>::max())
    {
        const std::size_t start = m_offset;
        const std::size_t limit = std::min(m_data.size(), start + std::min(remaining(), maxLen));
        std::size_t pos = start;
        while (pos < limit && m_data[pos] != std::byte{0}) {
            ++pos;
        }
        if (pos >= m_data.size() || m_data[pos] != std::byte{0}) {
            return false;
        }
        const std::size_t len = pos - start;
        if (len > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            return false;
        }
        out = QString::fromUtf8(
            reinterpret_cast<const char*>(m_data.data() + start),
            static_cast<qsizetype>(len));
        m_offset = pos + 1;
        return true;
    }

    bool readByteArray(QByteArray& out)
    {
        std::int32_t length = 0;
        if (!readI32(length) || length < 0) {
            return false;
        }
        const auto ulen = static_cast<std::size_t>(length);
        if (ulen > remaining()) {
            return false;
        }
        out = QByteArray(
            reinterpret_cast<const char*>(m_data.data() + m_offset),
            static_cast<qsizetype>(ulen));
        m_offset += ulen;
        return true;
    }

private:
    std::span<const std::byte> m_data;
    QString m_virtualFileName;
    std::size_t m_offset = 0;
};

Core::Result<DmxDocument> makeCorrupted(const ByteCursor& cursor, const QString& detail)
{
    return Core::Result<DmxDocument>::failure(
        Core::Error::ErrorCode::CorruptedData,
        QCoreApplication::translate("DmxBinaryReader", "Corrupted or truncated DMX binary data"),
        cursor.formatDetails(detail));
}

bool readSymbol(
    ByteCursor& cursor,
    int encodingVersion,
    const QVector<QString>& stringTable,
    QString& outSymbol,
    QString& outErrorDetail)
{
    if (encodingVersion == 1) {
        if (!cursor.readCStr(outSymbol)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading inline DMX v1 symbol");
            return false;
        }
        return true;
    }

    std::uint32_t index = 0;
    if (encodingVersion <= 4) {
        std::uint16_t index16 = 0;
        if (!cursor.readU16(index16)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading uint16 string table index");
            return false;
        }
        index = index16;
    } else {
        if (!cursor.readU32(index)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading uint32 string table index");
            return false;
        }
    }

    if (index >= static_cast<std::uint32_t>(stringTable.size())) {
        outErrorDetail = QStringLiteral("String table index %1 out of range (table size %2)")
                             .arg(index)
                             .arg(stringTable.size());
        return false;
    }

    outSymbol = stringTable[static_cast<qsizetype>(index)];
    return true;
}

bool readElementRef(
    ByteCursor& cursor,
    std::int32_t elementCount,
    DmxElementRef& outRef,
    QString& outErrorDetail)
{
    std::int32_t index = -1;
    if (!cursor.readI32(index)) {
        outErrorDetail = QStringLiteral("Unexpected EOF reading element reference index");
        return false;
    }

    outRef.index = index;
    outRef.stubGuid.clear();

    if (index == -2) {
        if (!cursor.readCStr(outRef.stubGuid)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading external element stub GUID");
            return false;
        }
        return true;
    }

    if (index < -2 || index >= elementCount) {
        outErrorDetail = QStringLiteral("Element reference index %1 out of range (element count %2)")
                             .arg(index)
                             .arg(elementCount);
        return false;
    }
    return true;
}

bool readTimeValue(ByteCursor& cursor, int encodingVersion, double& outSeconds) noexcept
{
    if (encodingVersion <= 2) {
        float seconds = 0.0f;
        if (!cursor.readFloat(seconds)) {
            return false;
        }
        outSeconds = static_cast<double>(seconds);
        return true;
    }

    std::int32_t ticks = 0;
    if (!cursor.readI32(ticks)) {
        return false;
    }
    outSeconds = static_cast<double>(ticks) / kTimeTicksPerSecond;
    return true;
}

bool readColorValue(ByteCursor& cursor, DmxColor& out) noexcept
{
    return cursor.readU8(out.r) && cursor.readU8(out.g) && cursor.readU8(out.b) && cursor.readU8(out.a);
}

bool readVec2Value(ByteCursor& cursor, DmxVec2& out) noexcept
{
    return cursor.readFloat(out.x) && cursor.readFloat(out.y);
}

bool readVec3Value(ByteCursor& cursor, DmxVec3& out) noexcept
{
    return cursor.readFloat(out.x) && cursor.readFloat(out.y) && cursor.readFloat(out.z);
}

bool readVec4Value(ByteCursor& cursor, DmxVec4& out) noexcept
{
    return cursor.readFloat(out.x) && cursor.readFloat(out.y) && cursor.readFloat(out.z) && cursor.readFloat(out.w);
}

bool readMatrixValue(ByteCursor& cursor, DmxMatrix& out) noexcept
{
    for (float& cell : out.m) {
        if (!cursor.readFloat(cell)) {
            return false;
        }
    }
    return true;
}

std::size_t minElementByteSize(DmxAttributeType type) noexcept
{
    switch (type) {
    case DmxAttributeType::Element:
    case DmxAttributeType::Int:
    case DmxAttributeType::Float:
    case DmxAttributeType::Binary:
    case DmxAttributeType::Time:
    case DmxAttributeType::Color:
        return 4;
    case DmxAttributeType::Bool:
    case DmxAttributeType::String:
        return 1;
    case DmxAttributeType::Vec2:
        return 8;
    case DmxAttributeType::Vec3:
    case DmxAttributeType::QAngle:
        return 12;
    case DmxAttributeType::Vec4:
    case DmxAttributeType::Quaternion:
        return 16;
    case DmxAttributeType::Matrix:
        return 64;
    case DmxAttributeType::Unknown:
        return 1;
    }
    return 1;
}

bool readScalarAttributeValue(
    ByteCursor& cursor,
    int encodingVersion,
    const QVector<QString>& stringTable,
    std::int32_t elementCount,
    DmxAttributeType type,
    DmxValue& outValue,
    QString& outErrorDetail)
{
    switch (type) {
    case DmxAttributeType::Element: {
        DmxElementRef ref;
        if (!readElementRef(cursor, elementCount, ref, outErrorDetail)) {
            return false;
        }
        outValue = std::move(ref);
        return true;
    }
    case DmxAttributeType::Int: {
        std::int32_t v = 0;
        if (!cursor.readI32(v)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Int attribute");
            return false;
        }
        outValue = v;
        return true;
    }
    case DmxAttributeType::Float: {
        float v = 0.0f;
        if (!cursor.readFloat(v)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Float attribute");
            return false;
        }
        outValue = v;
        return true;
    }
    case DmxAttributeType::Bool: {
        std::uint8_t b = 0;
        if (!cursor.readU8(b)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Bool attribute");
            return false;
        }
        outValue = (b != 0);
        return true;
    }
    case DmxAttributeType::String: {
        QString s;
        if (encodingVersion >= 4) {
            if (!readSymbol(cursor, encodingVersion, stringTable, s, outErrorDetail)) {
                return false;
            }
        } else {
            if (!cursor.readCStr(s)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading inline String attribute");
                return false;
            }
        }
        outValue = std::move(s);
        return true;
    }
    case DmxAttributeType::Binary: {
        QByteArray bytes;
        if (!cursor.readByteArray(bytes)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Binary attribute");
            return false;
        }
        outValue = std::move(bytes);
        return true;
    }
    case DmxAttributeType::Time: {
        double seconds = 0.0;
        if (!readTimeValue(cursor, encodingVersion, seconds)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Time attribute");
            return false;
        }
        outValue = seconds;
        return true;
    }
    case DmxAttributeType::Color: {
        DmxColor c;
        if (!readColorValue(cursor, c)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Color attribute");
            return false;
        }
        outValue = c;
        return true;
    }
    case DmxAttributeType::Vec2: {
        DmxVec2 v;
        if (!readVec2Value(cursor, v)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Vec2 attribute");
            return false;
        }
        outValue = v;
        return true;
    }
    case DmxAttributeType::Vec3:
    case DmxAttributeType::QAngle: {
        DmxVec3 v;
        if (!readVec3Value(cursor, v)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Vec3/QAngle attribute");
            return false;
        }
        outValue = v;
        return true;
    }
    case DmxAttributeType::Vec4:
    case DmxAttributeType::Quaternion: {
        DmxVec4 v;
        if (!readVec4Value(cursor, v)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Vec4/Quaternion attribute");
            return false;
        }
        outValue = v;
        return true;
    }
    case DmxAttributeType::Matrix: {
        DmxMatrix m;
        if (!readMatrixValue(cursor, m)) {
            outErrorDetail = QStringLiteral("Unexpected EOF reading Matrix attribute");
            return false;
        }
        outValue = m;
        return true;
    }
    case DmxAttributeType::Unknown:
        break;
    }

    outErrorDetail = QStringLiteral("Unsupported scalar DMX attribute type");
    return false;
}

bool readArrayAttributeValue(
    ByteCursor& cursor,
    int encodingVersion,
    std::int32_t elementCount,
    DmxAttributeType type,
    DmxValue& outValue,
    QString& outErrorDetail)
{
    std::int32_t count = 0;
    if (!cursor.readI32(count) || count < 0) {
        outErrorDetail = QStringLiteral("Invalid or truncated DMX array length");
        return false;
    }

    const std::size_t minElemBytes = minElementByteSize(type);
    if (static_cast<std::size_t>(count) > cursor.remaining() / minElemBytes) {
        outErrorDetail = QStringLiteral("DMX array length %1 exceeds remaining buffer (%2 bytes)")
                             .arg(count)
                             .arg(cursor.remaining());
        return false;
    }

    switch (type) {
    case DmxAttributeType::Element: {
        QVector<DmxElementRef> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            DmxElementRef ref;
            if (!readElementRef(cursor, elementCount, ref, outErrorDetail)) {
                return false;
            }
            items.push_back(std::move(ref));
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Int: {
        QVector<std::int32_t> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            std::int32_t v = 0;
            if (!cursor.readI32(v)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Int[] attribute");
                return false;
            }
            items.push_back(v);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Float: {
        QVector<float> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            float v = 0.0f;
            if (!cursor.readFloat(v)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Float[] attribute");
                return false;
            }
            items.push_back(v);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Bool: {
        QVector<bool> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            std::uint8_t b = 0;
            if (!cursor.readU8(b)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Bool[] attribute");
                return false;
            }
            items.push_back(b != 0);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::String: {
        // Valve DMX binary quirk: String[] (type 19) ALWAYS uses inline null-terminated CStr
        // across all versions (v1..v5), even though scalar String (type 5) uses the string table in v4..v5.
        QVector<QString> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            QString s;
            if (!cursor.readCStr(s)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading inline String[] element");
                return false;
            }
            items.push_back(std::move(s));
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Binary: {
        QVector<QByteArray> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            QByteArray bytes;
            if (!cursor.readByteArray(bytes)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Binary[] element");
                return false;
            }
            items.push_back(std::move(bytes));
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Time: {
        QVector<double> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            double seconds = 0.0;
            if (!readTimeValue(cursor, encodingVersion, seconds)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Time[] element");
                return false;
            }
            items.push_back(seconds);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Color: {
        QVector<DmxColor> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            DmxColor c;
            if (!readColorValue(cursor, c)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Color[] element");
                return false;
            }
            items.push_back(c);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Vec2: {
        QVector<DmxVec2> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            DmxVec2 v;
            if (!readVec2Value(cursor, v)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Vec2[] element");
                return false;
            }
            items.push_back(v);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Vec3:
    case DmxAttributeType::QAngle: {
        QVector<DmxVec3> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            DmxVec3 v;
            if (!readVec3Value(cursor, v)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Vec3[]/QAngle[] element");
                return false;
            }
            items.push_back(v);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Vec4:
    case DmxAttributeType::Quaternion: {
        QVector<DmxVec4> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            DmxVec4 v;
            if (!readVec4Value(cursor, v)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Vec4[]/Quaternion[] element");
                return false;
            }
            items.push_back(v);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Matrix: {
        QVector<DmxMatrix> items;
        items.reserve(count);
        for (std::int32_t i = 0; i < count; ++i) {
            DmxMatrix m;
            if (!readMatrixValue(cursor, m)) {
                outErrorDetail = QStringLiteral("Unexpected EOF reading Matrix[] element");
                return false;
            }
            items.push_back(m);
        }
        outValue = std::move(items);
        return true;
    }
    case DmxAttributeType::Unknown:
        break;
    }

    outErrorDetail = QStringLiteral("Unsupported array DMX attribute type");
    return false;
}

} // namespace

Core::Result<DmxDocument> DmxBinaryReader::parse(
    std::span<const std::byte> data,
    const QString& virtualFileName)
{
    if (data.empty()) {
        return Core::Result<DmxDocument>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("DmxBinaryReader", "DMX input buffer is empty"),
            virtualFileName);
    }

    ByteCursor cursor(data, virtualFileName);

    // 1. Parse DMX header: <!-- dmx encoding binary <encVer> format <fmt> <fmtVer> -->\n\0
    QString headerLine;
    if (!cursor.readCStr(headerLine, kMaxHeaderScanBytes)) {
        return Core::Result<DmxDocument>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("DmxBinaryReader", "Invalid DMX header: missing null terminator"),
            cursor.formatDetails(QStringLiteral("No null-terminated DMX header within first 512 bytes")));
    }

    const QString trimmedHeader = headerLine.trimmed();
    static const QRegularExpression kHeaderRegex(
        QStringLiteral(R"(^<!--\s*dmx\s+encoding\s+(\S+)\s+(\d+)\s+format\s+(\S+)\s+(\d+)\s*-->$)"),
        QRegularExpression::CaseInsensitiveOption);

    const QRegularExpressionMatch match = kHeaderRegex.match(trimmedHeader);
    if (!match.hasMatch()) {
        return Core::Result<DmxDocument>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("DmxBinaryReader", "Invalid DMX file header"),
            cursor.formatDetails(QStringLiteral("Header was: %1").arg(trimmedHeader)));
    }

    const QString encodingName = match.captured(1);
    if (encodingName.compare(QLatin1String("binary"), Qt::CaseInsensitive) != 0) {
        return Core::Result<DmxDocument>::failure(
            Core::Error::ErrorCode::NotSupported,
            QCoreApplication::translate("DmxBinaryReader", "Unsupported DMX encoding '%1'; only binary DMX is supported")
                .arg(encodingName),
            cursor.formatDetails(trimmedHeader));
    }

    bool encOk = false;
    bool fmtOk = false;
    const int encodingVersion = match.captured(2).toInt(&encOk);
    const QString formatName = match.captured(3);
    const int formatVersion = match.captured(4).toInt(&fmtOk);

    if (!encOk || !fmtOk) {
        return Core::Result<DmxDocument>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("DmxBinaryReader", "Invalid numeric version in DMX header"),
            cursor.formatDetails(trimmedHeader));
    }

    if (encodingVersion < kMinSupportedEncodingVersion || encodingVersion > kMaxSupportedEncodingVersion) {
        return Core::Result<DmxDocument>::failure(
            Core::Error::ErrorCode::NotSupported,
            QCoreApplication::translate("DmxBinaryReader", "Unsupported DMX binary version %1 (supported: 1-5)")
                .arg(encodingVersion),
            cursor.formatDetails(trimmedHeader));
    }

    DmxDocument doc;
    doc.encodingVersion = encodingVersion;
    doc.formatName = formatName;
    doc.formatVersion = formatVersion;

    // 2. Read string table (v2-v3: uint16 count; v4-v5: uint32 count; v1: none)
    QVector<QString> stringTable;
    if (encodingVersion >= 2) {
        std::uint32_t stringCount = 0;
        if (encodingVersion <= 3) {
            std::uint16_t count16 = 0;
            if (!cursor.readU16(count16)) {
                return makeCorrupted(cursor, QStringLiteral("Unexpected EOF reading uint16 string table count"));
            }
            stringCount = count16;
        } else {
            if (!cursor.readU32(stringCount)) {
                return makeCorrupted(cursor, QStringLiteral("Unexpected EOF reading uint32 string table count"));
            }
        }

        if (static_cast<std::size_t>(stringCount) > cursor.remaining()) {
            return makeCorrupted(
                cursor,
                QStringLiteral("String table count %1 exceeds remaining bytes %2")
                    .arg(stringCount)
                    .arg(cursor.remaining()));
        }

        stringTable.reserve(static_cast<qsizetype>(stringCount));
        for (std::uint32_t i = 0; i < stringCount; ++i) {
            QString entry;
            if (!cursor.readCStr(entry)) {
                return makeCorrupted(
                    cursor,
                    QStringLiteral("Unexpected EOF reading string table entry %1 of %2").arg(i).arg(stringCount));
            }
            stringTable.push_back(std::move(entry));
        }
    }

    // 3. Read element directory (type, name, 16-byte GUID)
    std::int32_t elementCount = 0;
    if (!cursor.readI32(elementCount) || elementCount < 0) {
        return makeCorrupted(cursor, QStringLiteral("Invalid or truncated DMX element count"));
    }

    // Each element header requires at least 16 bytes for GUID plus type/name fields.
    if (static_cast<std::size_t>(elementCount) > cursor.remaining() / 16) {
        return makeCorrupted(
            cursor,
            QStringLiteral("Element count %1 exceeds maximum possible for remaining %2 bytes")
                .arg(elementCount)
                .arg(cursor.remaining()));
    }

    doc.elements.resize(elementCount);
    QString errDetail;
    for (std::int32_t i = 0; i < elementCount; ++i) {
        DmxElement& elem = doc.elements[i];

        if (!readSymbol(cursor, encodingVersion, stringTable, elem.type, errDetail)) {
            return makeCorrupted(cursor, QStringLiteral("Element %1 type: %2").arg(i).arg(errDetail));
        }

        if (encodingVersion <= 3) {
            if (!cursor.readCStr(elem.name)) {
                return makeCorrupted(cursor, QStringLiteral("Unexpected EOF reading inline name for element %1").arg(i));
            }
        } else {
            if (!readSymbol(cursor, encodingVersion, stringTable, elem.name, errDetail)) {
                return makeCorrupted(cursor, QStringLiteral("Element %1 name: %2").arg(i).arg(errDetail));
            }
        }

        if (!cursor.readBytes(elem.guid.data(), elem.guid.size())) {
            return makeCorrupted(cursor, QStringLiteral("Unexpected EOF reading 16-byte GUID for element %1").arg(i));
        }
    }

    // 4. Read attributes for every element
    for (std::int32_t elemIdx = 0; elemIdx < elementCount; ++elemIdx) {
        DmxElement& elem = doc.elements[elemIdx];

        std::int32_t attrCount = 0;
        if (!cursor.readI32(attrCount) || attrCount < 0) {
            return makeCorrupted(
                cursor,
                QStringLiteral("Invalid or truncated attribute count for element %1 ('%2')")
                    .arg(elemIdx)
                    .arg(elem.name));
        }

        // Each attribute needs at least 1 byte for name/index + 1 byte for type ID.
        if (static_cast<std::size_t>(attrCount) > cursor.remaining() / 2) {
            return makeCorrupted(
                cursor,
                QStringLiteral("Attribute count %1 for element %2 exceeds remaining %3 bytes")
                    .arg(attrCount)
                    .arg(elemIdx)
                    .arg(cursor.remaining()));
        }

        elem.attributes.reserve(attrCount);
        for (std::int32_t attrIdx = 0; attrIdx < attrCount; ++attrIdx) {
            DmxAttribute attr;

            if (!readSymbol(cursor, encodingVersion, stringTable, attr.name, errDetail)) {
                return makeCorrupted(
                    cursor,
                    QStringLiteral("Element %1 attr %2 name: %3").arg(elemIdx).arg(attrIdx).arg(errDetail));
            }

            std::uint8_t rawType = 0;
            if (!cursor.readU8(rawType)) {
                return makeCorrupted(
                    cursor,
                    QStringLiteral("Unexpected EOF reading type ID for attribute '%1' on element %2")
                        .arg(attr.name)
                        .arg(elemIdx));
            }

            if (rawType >= 1 && rawType <= 14) {
                attr.isArray = false;
                attr.type = static_cast<DmxAttributeType>(rawType);
            } else if (rawType >= 15 && rawType <= 28) {
                attr.isArray = true;
                attr.type = static_cast<DmxAttributeType>(rawType - 14);
            } else {
                return makeCorrupted(
                    cursor,
                    QStringLiteral("Invalid DMX attribute type ID %1 for attribute '%2' on element %3")
                        .arg(rawType)
                        .arg(attr.name)
                        .arg(elemIdx));
            }

            const bool ok = attr.isArray
                ? readArrayAttributeValue(cursor, encodingVersion, elementCount, attr.type, attr.value, errDetail)
                : readScalarAttributeValue(
                    cursor,
                    encodingVersion,
                    stringTable,
                    elementCount,
                    attr.type,
                    attr.value,
                    errDetail);

            if (!ok) {
                return makeCorrupted(
                    cursor,
                    QStringLiteral("Element %1 attr '%2': %3").arg(elemIdx).arg(attr.name, errDetail));
            }

            elem.attributes.push_back(std::move(attr));
        }
    }

    return Core::Result<DmxDocument>::success(std::move(doc));
}

} // namespace Domain::Particle
