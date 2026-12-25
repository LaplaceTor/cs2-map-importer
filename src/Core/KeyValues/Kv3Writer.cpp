#include "Core/KeyValues/Kv3Writer.h"

#include <QByteArray>
#include <QCoreApplication>

#include <charconv>
#include <cmath>
#include <cstdint>
#include <type_traits>

#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/AtomicFile.h"

namespace Core::KeyValues {

namespace {

bool isCompactScalarArray(const Kv3Array& arr) noexcept
{
    if (arr.items.empty() || arr.items.size() > 4) {
        return false;
    }
    for (const Kv3Value& item : arr.items) {
        if (!item.isBool() && !item.isInt() && !item.isDouble()) {
            return false;
        }
    }
    return true;
}

void writeValue(QString& out, const Kv3Value& value, int depth, const Kv3WriteOptions& options);

void writeObject(QString& out, const Kv3Object& obj, int depth, const Kv3WriteOptions& options)
{
    if (obj.entries.empty()) {
        out.append(QLatin1String("{}"));
        return;
    }

    out.append(QLatin1String("{\n"));
    for (const Kv3ObjectEntry& entry : obj.entries) {
        Kv3Writer::appendIndent(out, depth + 1);
        Kv3Writer::appendKey(out, entry.key);
        out.append(QLatin1String(" = "));
        writeValue(out, entry.value, depth + 1, options);
        out.append(QLatin1Char('\n'));
    }
    Kv3Writer::appendIndent(out, depth);
    out.append(QLatin1Char('}'));
}

void writeArray(QString& out, const Kv3Array& arr, int depth, const Kv3WriteOptions& options)
{
    if (arr.items.empty()) {
        out.append(QLatin1String("[]"));
        return;
    }

    if (isCompactScalarArray(arr)) {
        out.append(QLatin1String("[ "));
        for (std::size_t i = 0; i < arr.items.size(); ++i) {
            if (i > 0) {
                out.append(QLatin1String(", "));
            }
            writeValue(out, arr.items[i], depth, options);
        }
        out.append(QLatin1String(" ]"));
        return;
    }

    out.append(QLatin1String("[\n"));
    for (const Kv3Value& item : arr.items) {
        Kv3Writer::appendIndent(out, depth + 1);
        writeValue(out, item, depth + 1, options);
        out.append(QLatin1String(",\n"));
    }
    Kv3Writer::appendIndent(out, depth);
    out.append(QLatin1Char(']'));
}

void writeValue(QString& out, const Kv3Value& value, int depth, const Kv3WriteOptions& options)
{
    std::visit(
        [&](const auto& v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, std::monostate>) {
                out.append(QLatin1String("null"));
            } else if constexpr (std::is_same_v<T, bool>) {
                out.append(v ? QLatin1String("true") : QLatin1String("false"));
            } else if constexpr (std::is_same_v<T, std::int64_t>) {
                out.append(QString::number(v));
            } else if constexpr (std::is_same_v<T, double>) {
                Kv3Writer::appendFloat(out, v, options.floatFormat);
            } else if constexpr (std::is_same_v<T, QString>) {
                Kv3Writer::appendQuotedString(out, v);
            } else if constexpr (std::is_same_v<T, Kv3ResourceString>) {
                out.append(QLatin1String("resource:"));
                Kv3Writer::appendQuotedString(out, v.path);
            } else if constexpr (std::is_same_v<T, Kv3Array>) {
                writeArray(out, v, depth, options);
            } else if constexpr (std::is_same_v<T, Kv3Object>) {
                writeObject(out, v, depth, options);
            }
        },
        value.storage);
}

} // namespace

bool Kv3Writer::isValidUnquotedIdentifier(QStringView key) noexcept
{
    if (key.isEmpty()) {
        return false;
    }
    const ushort first = key.at(0).unicode();
    const bool firstOk =
        (first >= 'A' && first <= 'Z') ||
        (first >= 'a' && first <= 'z') ||
        first == '_';
    if (!firstOk) {
        return false;
    }
    for (qsizetype i = 1; i < key.size(); ++i) {
        const ushort ch = key.at(i).unicode();
        const bool chOk =
            (ch >= 'A' && ch <= 'Z') ||
            (ch >= 'a' && ch <= 'z') ||
            (ch >= '0' && ch <= '9') ||
            ch == '_';
        if (!chOk) {
            return false;
        }
    }
    return true;
}

void Kv3Writer::appendIndent(QString& out, int depth)
{
    for (int i = 0; i < depth; ++i) {
        out.append(QLatin1Char('\t'));
    }
}

void Kv3Writer::appendQuotedString(QString& out, QStringView text)
{
    out.append(QLatin1Char('"'));
    for (const QChar ch : text) {
        switch (ch.unicode()) {
        case '\\':
            out.append(QLatin1String("\\\\"));
            break;
        case '"':
            out.append(QLatin1String("\\\""));
            break;
        case '\n':
            out.append(QLatin1String("\\n"));
            break;
        case '\r':
            out.append(QLatin1String("\\r"));
            break;
        case '\t':
            out.append(QLatin1String("\\t"));
            break;
        default:
            out.append(ch);
            break;
        }
    }
    out.append(QLatin1Char('"'));
}

QString Kv3Writer::escapeString(QStringView text)
{
    QString out;
    out.reserve(text.size() + 4);
    for (const QChar ch : text) {
        switch (ch.unicode()) {
        case '\\':
            out.append(QLatin1String("\\\\"));
            break;
        case '"':
            out.append(QLatin1String("\\\""));
            break;
        case '\n':
            out.append(QLatin1String("\\n"));
            break;
        case '\r':
            out.append(QLatin1String("\\r"));
            break;
        case '\t':
            out.append(QLatin1String("\\t"));
            break;
        default:
            out.append(ch);
            break;
        }
    }
    return out;
}

void Kv3Writer::appendKey(QString& out, QStringView key)
{
    if (isValidUnquotedIdentifier(key)) {
        out.append(key);
    } else {
        appendQuotedString(out, key);
    }
}

QString Kv3Writer::formatKey(QStringView key)
{
    QString out;
    out.reserve(key.size() + 2);
    appendKey(out, key);
    return out;
}

QString Kv3Writer::formatFixedFloat(double value, int maxDecimals, bool ensureDecimalPoint)
{
    if (!std::isfinite(value)) {
        return ensureDecimalPoint ? QStringLiteral("0.0") : QStringLiteral("0");
    }
    const double eps = (maxDecimals >= 6) ? 1e-7 : std::pow(10.0, -(maxDecimals + 1));
    if (std::abs(value) < eps) {
        value = 0.0;
    }

    char buf[64];
    const auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), value, std::chars_format::fixed, maxDecimals);
    if (ec != std::errc{}) {
        return QString::number(value, 'f', maxDecimals);
    }

    std::size_t len = static_cast<std::size_t>(ptr - buf);
    const char* dot = nullptr;
    for (std::size_t i = 0; i < len; ++i) {
        if (buf[i] == '.') {
            dot = buf + i;
            break;
        }
    }
    if (dot != nullptr) {
        while (len > 0 && buf[len - 1] == '0') {
            --len;
        }
        if (len > 0 && buf[len - 1] == '.') {
            if (ensureDecimalPoint) {
                if (len < sizeof(buf)) {
                    buf[len++] = '0';
                }
            } else {
                --len;
            }
        }
    } else if (ensureDecimalPoint && len + 2 <= sizeof(buf)) {
        buf[len++] = '.';
        buf[len++] = '0';
    }

    if ((len == 2 && buf[0] == '-' && buf[1] == '0') ||
        (len == 4 && buf[0] == '-' && buf[1] == '0' && buf[2] == '.' && buf[3] == '0')) {
        return ensureDecimalPoint ? QStringLiteral("0.0") : QStringLiteral("0");
    }

    return QString::fromLatin1(buf, static_cast<qsizetype>(len));
}

void Kv3Writer::appendFloat(QString& out, double value, Kv3FloatFormat format)
{
    if (format == Kv3FloatFormat::FixedTrimmed) {
        out.append(formatFixedFloat(value, 6, false));
        return;
    }
    if (format == Kv3FloatFormat::FixedDotZero) {
        out.append(formatFixedFloat(value, 6, true));
        return;
    }

    if (!std::isfinite(value) || value == 0.0) {
        out.append(QLatin1String("0.0"));
        return;
    }

    QString formatted = QString::number(value, 'g', 7);
    if (!formatted.contains(QLatin1Char('.')) &&
        !formatted.contains(QLatin1Char('e')) &&
        !formatted.contains(QLatin1Char('E'))) {
        formatted.append(QLatin1String(".0"));
    }
    out.append(formatted);
}

QString Kv3Writer::writeToString(
    const Kv3Object& root,
    QStringView header,
    const Kv3WriteOptions& options)
{
    QString out;
    out.reserve(4096);
    if (!header.isEmpty()) {
        out.append(header);
        out.append(QLatin1Char('\n'));
    }
    writeObject(out, root, 0, options);
    out.append(QLatin1Char('\n'));
    return out;
}

Core::Result<void> Kv3Writer::writeTextToFile(
    const QString& text,
    const Core::Path::FilesystemPath& destPath,
    const Core::Path::FilesystemPath& expectedBaseDir,
    const QString& stageLabel)
{
    if (destPath.isEmpty()) {
        return Core::Result<void>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("Kv3Writer", "Output KV3 file path cannot be empty"));
    }

    const Core::Error::ExecutionContext ctx{
        stageLabel.isEmpty() ? QStringLiteral("Writing KV3 file") : stageLabel,
        QString(),
        destPath.toString(),
    };

    return Core::Error::ExecutionGuard::guard<void>(
        [&]() -> Core::Result<void> {
            const QByteArray payload = text.toUtf8();
            Core::FileSystem::AtomicFile::writeAtomic(destPath.toString(), payload, expectedBaseDir);
            return Core::Result<void>::success();
        },
        ctx,
        QCoreApplication::translate("Kv3Writer", "Failed to write KV3 file '%1'").arg(destPath.toString()));
}

Core::Result<void> Kv3Writer::writeToFile(
    const Kv3Object& root,
    QStringView header,
    const Core::Path::FilesystemPath& destPath,
    const Core::Path::FilesystemPath& expectedBaseDir,
    const Kv3WriteOptions& options,
    const QString& stageLabel)
{
    return writeTextToFile(
        writeToString(root, header, options),
        destPath,
        expectedBaseDir,
        stageLabel);
}

} // namespace Core::KeyValues
