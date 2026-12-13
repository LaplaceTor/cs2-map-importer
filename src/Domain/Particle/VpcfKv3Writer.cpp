#include "Domain/Particle/VpcfKv3Writer.h"

#include <QByteArray>
#include <QCoreApplication>

#include <cmath>
#include <cstdint>
#include <type_traits>

#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/AtomicFile.h"

namespace Domain::Particle {

namespace {

bool isValidUnquotedKv3Identifier(QStringView key) noexcept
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

void appendIndent(QString& out, int depth)
{
    for (int i = 0; i < depth; ++i) {
        out.append(QLatin1Char('\t'));
    }
}

void appendQuotedString(QString& out, QStringView text)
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

void appendKey(QString& out, QStringView key)
{
    if (isValidUnquotedKv3Identifier(key)) {
        out.append(key);
    } else {
        appendQuotedString(out, key);
    }
}

void appendFiniteDouble(QString& out, double value)
{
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

void writeValue(QString& out, const Kv3Value& value, int depth);

void writeObject(QString& out, const Kv3Object& obj, int depth)
{
    if (obj.entries.empty()) {
        out.append(QLatin1String("{}"));
        return;
    }

    out.append(QLatin1String("{\n"));
    for (const Kv3ObjectEntry& entry : obj.entries) {
        appendIndent(out, depth + 1);
        appendKey(out, entry.key);
        out.append(QLatin1String(" = "));
        writeValue(out, entry.value, depth + 1);
        out.append(QLatin1Char('\n'));
    }
    appendIndent(out, depth);
    out.append(QLatin1Char('}'));
}

void writeArray(QString& out, const Kv3Array& arr, int depth)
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
            writeValue(out, arr.items[i], depth);
        }
        out.append(QLatin1String(" ]"));
        return;
    }

    out.append(QLatin1String("[\n"));
    for (const Kv3Value& item : arr.items) {
        appendIndent(out, depth + 1);
        writeValue(out, item, depth + 1);
        out.append(QLatin1String(",\n"));
    }
    appendIndent(out, depth);
    out.append(QLatin1Char(']'));
}

void writeValue(QString& out, const Kv3Value& value, int depth)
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
                appendFiniteDouble(out, v);
            } else if constexpr (std::is_same_v<T, QString>) {
                appendQuotedString(out, v);
            } else if constexpr (std::is_same_v<T, Kv3ResourceString>) {
                out.append(QLatin1String("resource:"));
                appendQuotedString(out, v.path);
            } else if constexpr (std::is_same_v<T, Kv3Array>) {
                writeArray(out, v, depth);
            } else if constexpr (std::is_same_v<T, Kv3Object>) {
                writeObject(out, v, depth);
            }
        },
        value.storage);
}

} // namespace

QString VpcfKv3Writer::writeToString(const Kv3Object& root)
{
    QString out;
    out.reserve(4096);
    out.append(QLatin1String(kVpcf66Header));
    out.append(QLatin1Char('\n'));
    writeObject(out, root, 0);
    out.append(QLatin1Char('\n'));
    return out;
}

Core::Result<void> VpcfKv3Writer::writeToFile(
    const Kv3Object& root,
    const Core::Path::FilesystemPath& destPath,
    const Core::Path::FilesystemPath& expectedBaseDir)
{
    const Core::Error::ExecutionContext ctx{
        QStringLiteral("Writing VPCF KV3 file"),
        QString(),
        destPath.toString(),
    };

    return Core::Error::ExecutionGuard::guard<void>(
        [&]() -> Core::Result<void> {
            const QByteArray payload = writeToString(root).toUtf8();
            Core::FileSystem::AtomicFile::writeAtomic(destPath.toString(), payload, expectedBaseDir);
            return Core::Result<void>::success();
        },
        ctx,
        QCoreApplication::translate("VpcfKv3Writer", "Failed to write VPCF file '%1'").arg(destPath.toString()));
}

} // namespace Domain::Particle
