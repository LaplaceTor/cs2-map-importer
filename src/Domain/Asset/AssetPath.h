#pragma once

#include "Core/Path/FilesystemPath.h"
#include <QHashFunctions>
#include <QString>
#include <optional>

namespace Domain::Asset {

class AssetPath {
public:
    AssetPath();
    explicit AssetPath(const QString& path);

    bool isEmpty() const;
    bool isValid() const;

    QString fileName() const;
    QString extension() const;
    QString directory() const;
    QString toString() const;

    Core::Path::FilesystemPath toFilesystemPath(const Core::Path::FilesystemPath& baseDir) const;
    Core::Path::FilesystemPath resolve(const Core::Path::FilesystemPath& baseDir) const;

    static std::optional<AssetPath> fromFilesystemPath(const Core::Path::FilesystemPath& baseDir,
                                                      const Core::Path::FilesystemPath& filePath);
    static QString sanitizeAssetName(const QString& assetName, const QString& replacement = QStringLiteral("_"));

    /**
     * @brief Normalizes a Valve game-relative asset path (slashes, leading '/', duplicate '//',
     *        lowercase, and AssetPath traversal/syntax validation), optionally enforcing a root
     *        directory prefix (e.g. "models/", "materials/") and extension (e.g. ".mdl", ".vmt").
     * @return Canonical lowercase relative path, or empty string if invalid/unsafe.
     */
    static QString normalizeAssetRelativePath(
        const QString& rawPath,
        QStringView requiredPrefix = {},
        QStringView requiredExtension = {});

    /**
     * @brief Normalizes a relative path ('\' -> '/', strips leading '/' and './', collapses '//',
     *        rejects absolute/drive/traversal segments via AssetPath validation), preserving case
     *        unless @p toLower is true.
     */
    static QString normalizeRelativePath(const QString& rawPath, bool toLower = false);

    /**
     * @brief Replaces the final extension of a relative asset path (or strips it when newExtension is empty).
     */
    static QString replaceExtension(const QString& relativePath, QStringView newExtension);

    bool operator==(const AssetPath& other) const;
    bool operator!=(const AssetPath& other) const;
    bool operator<(const AssetPath& other) const;

    friend size_t qHash(const AssetPath& key, size_t seed = 0) noexcept {
        return ::qHash(key.m_path, seed);
    }

private:
    void processPath(const QString& path);

    QString m_path;
};

} // namespace Domain::Asset

