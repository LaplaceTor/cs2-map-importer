#pragma once

#include <QString>

#include "Core/Async/CancellationToken.h"
#include "Core/Logging/TaskLoggingContext.h"
#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"

namespace Domain::Tool {

struct ResourceInfoOptions {
    Core::Path::FilesystemPath cs2BaseDir;
    QString inputResource;          ///< Resource path inside game VPK/files (e.g. agents/models/...vmdl_c)
    QString blockName = QStringLiteral("DATA");
    bool bareMode = true;
    int timeoutMs = 15000;
    Core::Async::CancellationToken cancellationToken;
};

struct ResourceInfoToolResult {
    QString stdOut;
    QString stdErr;
    int exitCode = 0;
};

/**
 * @brief Domain CLI wrapper for Valve's resourceinfo.exe tool.
 */
class ResourceInfoTool {
public:
    static Core::Result<ResourceInfoToolResult> extractBlock(
        const ResourceInfoOptions& options,
        Core::Logging::TaskLoggingContext* taskCtx = nullptr);
};

} // namespace Domain::Tool
