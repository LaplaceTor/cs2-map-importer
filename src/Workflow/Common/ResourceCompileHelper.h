#pragma once

#include <QString>
#include <QStringList>

#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"
#include "Domain/Tool/ResourceCompilerTool.h"
#include "Workflow/Common/ImportContext.h"

namespace Workflow::Common {

struct ResourceCompileRequest {
    Core::Path::FilesystemPath cs2BaseDir;
    Core::Path::FilesystemPath resourceCompilerExeOverride;
    QStringList inputFiles;
    int timeoutMs = 0;         ///< 0 keeps ResourceCompilerOptions default
    bool forceCompile = true;
    bool verbose = true;
    QString stepDescription;
    double stepTargetProgress = -1.0; ///< >= 0 runs via ImportContext::runStep; < 0 updates current message directly
};

/**
 * @brief Shared ResourceCompilerTool batch invocation helper for all asset workflows.
 */
class ResourceCompileHelper {
public:
    static Core::Result<Domain::Tool::ResourceCompilerToolResult> compileBatch(
        const ResourceCompileRequest& request,
        const ImportContext& context);
};

} // namespace Workflow::Common
