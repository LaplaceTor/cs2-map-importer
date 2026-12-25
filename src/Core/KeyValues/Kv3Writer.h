#pragma once

#include <QString>
#include <QStringView>

#include "Core/KeyValues/Kv3Document.h"
#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"

namespace Core::KeyValues {

enum class Kv3FloatFormat : int {
    CompactGeneral,   ///< 'g' precision 7, ensures ".0" for whole numbers
    FixedTrimmed,     ///< fixed precision 6, trims trailing zeros (e.g. 1.5, 0)
    FixedDotZero,     ///< fixed precision 6, trims trailing zeros keeping ".0" (e.g. 1.5, 0.0)
};

struct Kv3WriteOptions {
    Kv3FloatFormat floatFormat = Kv3FloatFormat::CompactGeneral;
    bool trailingCommaOnObjects = false;
};

/**
 * @brief Deterministic KV3 text serializer, formatting primitives, and atomic file writer.
 */
class Kv3Writer {
public:
    static constexpr const char* kGenericHeader =
        "<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} "
        "format:generic:version{7412167c-06e9-4698-aff2-e63eb59037e7} -->";

    static bool isValidUnquotedIdentifier(QStringView key) noexcept;
    static void appendIndent(QString& out, int depth);
    static void appendQuotedString(QString& out, QStringView text);
    static QString escapeString(QStringView text);
    static void appendKey(QString& out, QStringView key);
    static QString formatKey(QStringView key);

    /**
     * @brief Formats a finite floating-point value using fixed precision with trailing zero trimming.
     * Non-finite and negative zero values normalize to "0" (or "0.0" when ensureDecimalPoint is true).
     */
    static QString formatFixedFloat(double value, int maxDecimals = 6, bool ensureDecimalPoint = false);
    static void appendFloat(QString& out, double value, Kv3FloatFormat format = Kv3FloatFormat::CompactGeneral);

    /**
     * @brief Serializes a KV3 root object with the specified header to UTF-8 QString text.
     */
    static QString writeToString(
        const Kv3Object& root,
        QStringView header = QStringView(),
        const Kv3WriteOptions& options = {});

    /**
     * @brief Atomically writes KV3 text using AtomicFile with kernel-handle base-dir validation.
     */
    static Core::Result<void> writeTextToFile(
        const QString& text,
        const Core::Path::FilesystemPath& destPath,
        const Core::Path::FilesystemPath& expectedBaseDir = {},
        const QString& stageLabel = QString());

    /**
     * @brief Serializes and atomically writes a KV3 root object to disk.
     */
    static Core::Result<void> writeToFile(
        const Kv3Object& root,
        QStringView header,
        const Core::Path::FilesystemPath& destPath,
        const Core::Path::FilesystemPath& expectedBaseDir = {},
        const Kv3WriteOptions& options = {},
        const QString& stageLabel = QString());
};

} // namespace Core::KeyValues
