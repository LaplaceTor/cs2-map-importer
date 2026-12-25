#include "Domain/Tool/ResourceInfoTool.h"

#include <QCoreApplication>
#include <QDir>
#include <QStringList>

#include "Core/Error/ErrorCode.h"
#include "Core/Process/ProcessOptions.h"
#include "Core/Process/ProcessRunner.h"
#include "Domain/Tool/Cs2PathLayout.h"
#include "Domain/Tool/ToolErrors.h"

namespace Domain::Tool {

Core::Result<ResourceInfoToolResult> ResourceInfoTool::extractBlock(
    const ResourceInfoOptions& options,
    Core::Logging::TaskLoggingContext* taskCtx)
{
    if (options.cancellationToken.isCancelled()) {
        return Core::Result<ResourceInfoToolResult>::cancelled(
            QCoreApplication::translate("ResourceInfoTool", "resourceinfo execution cancelled"));
    }
    if (options.cs2BaseDir.isEmpty()) {
        return Core::Result<ResourceInfoToolResult>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("ResourceInfoTool", "CS2 installation directory path is empty."));
    }

    const Core::Path::FilesystemPath exePath = Cs2PathLayout::resourceInfoExecutable(options.cs2BaseDir);
    if (!exePath.exists()) {
        return Core::Result<ResourceInfoToolResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("ResourceInfoTool", "CS2 resourceinfo.exe was not found in the CS2 installation directory."),
            exePath.toString());
    }

    const Core::Path::FilesystemPath gameDir = Cs2PathLayout::gameDirectory(options.cs2BaseDir);
    if (!gameDir.exists()) {
        return Core::Result<ResourceInfoToolResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("ResourceInfoTool", "CS2 game/csgo directory was not found."),
            gameDir.toString());
    }

    QStringList args = {
        QStringLiteral("-game"),
        QDir::toNativeSeparators(gameDir.toString()),
        QStringLiteral("-i"),
        options.inputResource,
    };
    if (!options.blockName.isEmpty()) {
        args << QStringLiteral("-b") << options.blockName;
    }
    if (options.bareMode) {
        args << QStringLiteral("-baremode");
    }

    std::shared_ptr<Core::Logging::TaskLoggingContext> childTask;
    if (taskCtx != nullptr) {
        const QString cmdLine = QStringLiteral("%1 %2").arg(exePath.toString(), args.join(QLatin1Char(' ')));
        childTask = taskCtx->createToolSubTask(cmdLine);
    }

    Core::Process::ProcessOptions procOptions;
    procOptions.arguments = args;
    procOptions.workingDirectory = gameDir.toString();
    procOptions.timeout = options.timeoutMs;
    procOptions.cancellationToken = options.cancellationToken;
    if (childTask) {
        procOptions.onStdErrLine = [childTask](const QString& line) {
            childTask->logExternalToolOutput(line, Core::Logging::LogLevel::Warning);
        };
    }

    const auto procResult = Core::Process::ProcessRunner::run(exePath.toString(), args, procOptions);
    if (procResult.isCancelled() || options.cancellationToken.isCancelled()) {
        if (childTask) {
            childTask->cancelToolSubTask(
                QCoreApplication::translate("ResourceInfoTool", "resourceinfo cancelled"));
        }
        return Core::Result<ResourceInfoToolResult>::cancelled(
            QCoreApplication::translate("ResourceInfoTool", "resourceinfo cancelled"));
    }

    if (procResult.status == Core::Process::ProcessStatus::Crashed) {
        if (childTask) {
            childTask->failToolSubTask(procResult.errorMessage);
        }
        return Core::Result<ResourceInfoToolResult>::failure(
            ToolErrors::crashed(QStringLiteral("resourceinfo.exe"), procResult.errorMessage),
            QCoreApplication::translate("ResourceInfoTool", "resourceinfo.exe crashed"));
    }

    if (procResult.status == Core::Process::ProcessStatus::TimedOut) {
        if (childTask) {
            childTask->failToolSubTask(procResult.errorMessage);
        }
        return Core::Result<ResourceInfoToolResult>::failure(
            ToolErrors::timeout(QStringLiteral("resourceinfo.exe"), procResult.errorMessage),
            QCoreApplication::translate("ResourceInfoTool", "resourceinfo.exe timed out"));
    }

    if (!procResult.isSuccess()) {
        QString details = procResult.toError().details();
        if (details.isEmpty()) {
            details = procResult.errorMessage;
        }
        if (childTask) {
            childTask->failToolSubTask(details);
        }
        return Core::Result<ResourceInfoToolResult>::failure(
            ToolErrors::executionFailed(QStringLiteral("resourceinfo.exe"), procResult.exitCode, details),
            QCoreApplication::translate("ResourceInfoTool", "resourceinfo.exe failed for '%1'").arg(options.inputResource));
    }

    if (childTask) {
        childTask->finishToolSubTask(
            QCoreApplication::translate("ResourceInfoTool", "Extracted %1 block from %2")
                .arg(options.blockName, options.inputResource));
    }

    return Core::Result<ResourceInfoToolResult>::success(ResourceInfoToolResult{
        .stdOut = procResult.stdOut,
        .stdErr = procResult.stdErr,
        .exitCode = procResult.exitCode,
    });
}

} // namespace Domain::Tool
