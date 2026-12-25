#include "Workflow/Common/ResourceCompileHelper.h"

#include <QCoreApplication>

#include "Domain/Tool/Cs2PathLayout.h"

namespace Workflow::Common {

Core::Result<Domain::Tool::ResourceCompilerToolResult> ResourceCompileHelper::compileBatch(
    const ResourceCompileRequest& request,
    const ImportContext& context)
{
    if (request.inputFiles.isEmpty()) {
        return Core::Result<Domain::Tool::ResourceCompilerToolResult>::success(
            Domain::Tool::ResourceCompilerToolResult{});
    }

    if (context.isCancelled()) {
        return Core::Result<Domain::Tool::ResourceCompilerToolResult>::cancelled();
    }

    const Core::Path::FilesystemPath rcExe = request.resourceCompilerExeOverride.isEmpty()
        ? Domain::Tool::Cs2PathLayout::resourceCompilerExecutable(request.cs2BaseDir)
        : request.resourceCompilerExeOverride;

    auto invoke = [&]() -> Core::Result<Domain::Tool::ResourceCompilerToolResult> {
        Domain::Tool::ResourceCompilerOptions rcOpts;
        rcOpts.gameDir = Domain::Tool::Cs2PathLayout::gameDirectory(request.cs2BaseDir);
        rcOpts.inputFiles = request.inputFiles;
        rcOpts.forceCompile = request.forceCompile;
        rcOpts.verbose = request.verbose;
        if (request.timeoutMs > 0) {
            rcOpts.timeoutMs = request.timeoutMs;
        }
        rcOpts.cancellationToken = context.token();

        return Domain::Tool::ResourceCompilerTool::compileResources(
            rcExe, rcOpts, context.loggingContext());
    };

    const QString label = request.stepDescription.isEmpty()
        ? QCoreApplication::translate("ResourceCompileHelper", "Compiling %1 generated resource(s)")
              .arg(request.inputFiles.size())
        : request.stepDescription;

    if (request.stepTargetProgress >= 0.0) {
        return context.runStep(label, request.stepTargetProgress, invoke);
    }

    context.updateCurrentMessage(label);
    return invoke();
}

} // namespace Workflow::Common
