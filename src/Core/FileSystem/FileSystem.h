#pragma once

#include <QString>
#include <QStringList>
#include <QByteArray>
#include <QFile>
#include <QDir>
#include <QFileInfo>

#include "Core/Async/CancellationToken.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Error/Exception.h"
#include "Core/Path/FilesystemPath.h"

namespace Core::FileSystem {

class FileSystem {
public:
    static bool exists(const QString& path);
    static bool isFile(const QString& path);
    static bool isDirectory(const QString& path);

    static void createDirectory(const QString& path);
    static void remove(const QString& path);

    /**
     * @brief Copies a file or directory from source to destination.
     *
     * For files: if destination exists and overwrite is true, destination is overwritten.
     * For directories: performs a recursive merge copy (creates target subdirectories if missing
     * and overwrites individual files within destination if overwrite is true).
     *
     * Supports cooperative cancellation via CancellationToken. Chunked file copy cleans up
     * partially written destination files on cancellation.
     *
     * When @p expectedBaseDir is provided, every opened destination file is validated via
     * Win32 GetFinalPathNameByHandleW to guarantee that the kernel file object physically resides
     * within expectedBaseDir, closing TOCTOU directory swap and symlink/junction escape vulnerabilities.
     *
     * Throws Core::Error::Exception on failure or cancellation.
     */
    static void copy(
        const QString& source,
        const QString& destination,
        bool overwrite = true,
        const Core::Async::CancellationToken& token = {},
        const Core::Path::FilesystemPath& expectedBaseDir = {});

    static void move(
        const QString& source,
        const QString& destination,
        bool overwrite = true,
        const Core::Async::CancellationToken& token = {},
        const Core::Path::FilesystemPath& expectedBaseDir = {});
    static QByteArray readAll(const QString& filePath);
    static void writeAll(
        const QString& filePath,
        const QByteArray& data,
        const Core::Path::FilesystemPath& expectedBaseDir = {});

    /**
     * @brief Recursively expands files and directories matching any of @p allowedExtensions
     *        (case-insensitive, with or without leading dot), deduplicated and sorted case-insensitively.
     *
     * Supports cooperative cancellation via @p token; sets @p outCancelled to true when aborted early.
     * Non-existing paths matching an allowed extension are ignored unless @p includeMissingMatchingFiles is true.
     */
    static QStringList collectFilesByExtension(
        const QStringList& inputPaths,
        const QStringList& allowedExtensions,
        const Core::Async::CancellationToken& token = {},
        bool* outCancelled = nullptr,
        bool nativeSeparators = false,
        bool includeMissingMatchingFiles = false);

private:
    static void copyDirectoryHelper(
        const QString& source,
        const QString& destination,
        bool overwrite,
        const Core::Async::CancellationToken& token,
        const Core::Path::FilesystemPath& expectedBaseDir);
};

} // namespace Core::FileSystem
