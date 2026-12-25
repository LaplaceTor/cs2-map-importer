#pragma once

#include "FilesystemPath.h"
#include <QDir>
#include <QFileInfo>
#include <QString>

namespace Core::Path {

class PathUtils {
public:
    static QString normalize(const QString& path) {
        if (path.isEmpty()) return QString();
        return QDir::cleanPath(path);
    }

    static QString filename(const QString& path) {
        return QFileInfo(path).fileName();
    }

    static QString extension(const QString& path) {
        return QFileInfo(path).suffix();
    }

    static QString directory(const QString& path) {
        return QFileInfo(path).path();
    }

    static QString relativePath(const QString& path, const QString& baseDir) {
        return QDir(baseDir).relativeFilePath(path);
    }

    /**
     * @brief Checks if candidatePath is located inside baseDir (or its subdirectories).
     */
    static bool isSubpath(const QString& candidatePath, const QString& baseDir) {
        if (candidatePath.isEmpty() || baseDir.isEmpty()) {
            return false;
        }
        return FilesystemPath(candidatePath).isSubpathOf(FilesystemPath(baseDir));
    }

    /**
     * @brief Normalizes a filesystem directory root path with forward slashes and no trailing slash
     *        (except Windows drive roots such as "C:/").
     */
    static QString normalizeSearchRoot(const QString& path) {
        QString norm = normalize(path);
        while (norm.size() > 1 && norm.endsWith(QLatin1Char('/'))) {
            if (norm.size() == 3 && norm[1] == QLatin1Char(':')) {
                break;
            }
            norm.chop(1);
        }
        return norm;
    }

    /**
     * @brief Sanitizes a filename by replacing illegal host filesystem characters (< > : " / \ | ? * and control chars).
     */
    static QString sanitizeFilename(const QString& filename, const QString& replacement = QStringLiteral("_")) {
        if (filename.isEmpty()) return QString();
        QString result;
        result.reserve(filename.size());
        for (const QChar& c : filename) {
            const ushort u = c.unicode();
            if (u < 32 || c == QLatin1Char('<') || c == QLatin1Char('>') || c == QLatin1Char(':') ||
                c == QLatin1Char('"') || c == QLatin1Char('/') || c == QLatin1Char('\\') ||
                c == QLatin1Char('|') || c == QLatin1Char('?') || c == QLatin1Char('*')) {
                result.append(replacement);
            } else {
                result.append(c);
            }
        }
        return result;
    }

    /**
     * @brief Sanitizes a filename/identifier stem, replacing whitespace with '_' and falling back when empty.
     */
    static QString sanitizeIdentifier(const QString& raw, const QString& fallback = QStringLiteral("unnamed")) {
        QString s = sanitizeFilename(raw.trimmed(), QStringLiteral("_"));
        s.replace(QLatin1Char(' '), QLatin1Char('_'));
        return s.isEmpty() ? fallback : s;
    }
};

} // namespace Core::Path

