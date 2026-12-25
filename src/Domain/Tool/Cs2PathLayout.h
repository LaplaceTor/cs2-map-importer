#pragma once

#include "Core/Path/FilesystemPath.h"
#include <QString>

namespace Domain::Tool {

/**
 * @brief Standard path layout resolver for Counter-Strike 2 engine tools and directories.
 */
struct Cs2PathLayout {
    static inline Core::Path::FilesystemPath source1ImportExecutable(const Core::Path::FilesystemPath& cs2BaseDir) {
        return cs2BaseDir / QStringLiteral("game/bin/win64/source1import.exe");
    }

    static inline Core::Path::FilesystemPath resourceCompilerExecutable(const Core::Path::FilesystemPath& cs2BaseDir) {
        return cs2BaseDir / QStringLiteral("game/bin/win64/resourcecompiler.exe");
    }

    static inline Core::Path::FilesystemPath resourceInfoExecutable(const Core::Path::FilesystemPath& cs2BaseDir) {
        return cs2BaseDir / QStringLiteral("game/bin/win64/resourceinfo.exe");
    }

    static inline Core::Path::FilesystemPath gameDirectory(const Core::Path::FilesystemPath& cs2BaseDir) {
        return cs2BaseDir / QStringLiteral("game/csgo");
    }

    static inline Core::Path::FilesystemPath gameInfoFile(const Core::Path::FilesystemPath& cs2BaseDir) {
        return cs2BaseDir / QStringLiteral("game/csgo/gameinfo.gi");
    }

    static inline Core::Path::FilesystemPath vpkSignaturesFile(const Core::Path::FilesystemPath& cs2BaseDir) {
        return cs2BaseDir / QStringLiteral("game/bin/win64/vpk.signatures");
    }

    static inline Core::Path::FilesystemPath contentAddonsDirectory(const Core::Path::FilesystemPath& cs2BaseDir) {
        return cs2BaseDir / QStringLiteral("content/csgo_addons");
    }

    static inline Core::Path::FilesystemPath gameAddonsDirectory(const Core::Path::FilesystemPath& cs2BaseDir) {
        return cs2BaseDir / QStringLiteral("game/csgo_addons");
    }

    static inline Core::Path::FilesystemPath addonContentDirectory(
        const Core::Path::FilesystemPath& cs2BaseDir,
        const QString& addonName)
    {
        return contentAddonsDirectory(cs2BaseDir) / addonName;
    }

    static inline Core::Path::FilesystemPath addonGameDirectory(
        const Core::Path::FilesystemPath& cs2BaseDir,
        const QString& addonName)
    {
        return gameAddonsDirectory(cs2BaseDir) / addonName;
    }
};

inline Core::Path::FilesystemPath source1ImportExecutable(const Core::Path::FilesystemPath& cs2BaseDir) {
    return Cs2PathLayout::source1ImportExecutable(cs2BaseDir);
}

inline Core::Path::FilesystemPath resourceCompilerExecutable(const Core::Path::FilesystemPath& cs2BaseDir) {
    return Cs2PathLayout::resourceCompilerExecutable(cs2BaseDir);
}

inline Core::Path::FilesystemPath resourceInfoExecutable(const Core::Path::FilesystemPath& cs2BaseDir) {
    return Cs2PathLayout::resourceInfoExecutable(cs2BaseDir);
}

inline Core::Path::FilesystemPath gameDirectory(const Core::Path::FilesystemPath& cs2BaseDir) {
    return Cs2PathLayout::gameDirectory(cs2BaseDir);
}

} // namespace Domain::Tool
