#include "Workflow/Common/ArtifactRollbackTracker.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>

#include "Domain/Asset/AssetPath.h"

namespace Workflow::Common {

ArtifactRollbackTracker::ArtifactRollbackTracker(
    Core::Path::FilesystemPath contentAddonDir,
    Core::Path::FilesystemPath gameAddonDir)
    : m_contentAddonDir(std::move(contentAddonDir))
    , m_gameAddonDir(std::move(gameAddonDir))
{
}

void ArtifactRollbackTracker::recordCreatedFile(const QString& absPath)
{
    const QString key = QDir::cleanPath(absPath).toLower();
    if (key.isEmpty() || m_seenCreated.contains(key)) {
        return;
    }
    m_seenCreated.insert(key);
    m_createdFiles.append(absPath);
}

void ArtifactRollbackTracker::addCompilableFile(const QString& absPath)
{
    const QString key = QDir::cleanPath(absPath).toLower();
    if (key.isEmpty() || m_seenCompilable.contains(key)) {
        return;
    }
    m_seenCompilable.insert(key);
    m_compilableFiles.append(absPath);
}

int ArtifactRollbackTracker::rollback(
    const ImportContext& context,
    const QStringList& extraCompiledGameFiles) const
{
    int removed = 0;
    QSet<QString> removedPaths;

    auto removeIfWithin = [&](const QString& path, const Core::Path::FilesystemPath& expectedBaseDir) {
        const QString key = QDir::cleanPath(path).toLower();
        if (key.isEmpty() || removedPaths.contains(key)) {
            return;
        }
        if (!expectedBaseDir.isEmpty() && !Core::Path::FilesystemPath(path).isSubpathOf(expectedBaseDir)) {
            context.warning(QCoreApplication::translate(
                "ArtifactRollbackTracker",
                "Skipping rollback cleanup of artifact outside expected base directory: %1").arg(path));
            return;
        }
        QFile file(path);
        if (file.exists()) {
            if (file.remove()) {
                removedPaths.insert(key);
                ++removed;
            } else {
                context.warning(QCoreApplication::translate(
                    "ArtifactRollbackTracker",
                    "Failed to remove generated artifact during rollback: %1 (%2)")
                    .arg(path, file.errorString()));
            }
        }
    };

    for (auto it = extraCompiledGameFiles.crbegin(); it != extraCompiledGameFiles.crend(); ++it) {
        removeIfWithin(*it, m_gameAddonDir);
    }

    for (auto it = m_createdFiles.crbegin(); it != m_createdFiles.crend(); ++it) {
        const QString& contentPath = *it;
        if (!m_contentAddonDir.isEmpty() && !m_gameAddonDir.isEmpty()) {
            const auto relOpt = Domain::Asset::AssetPath::fromFilesystemPath(
                m_contentAddonDir, Core::Path::FilesystemPath(contentPath));
            if (relOpt.has_value()) {
                const auto compiledOpt = m_gameAddonDir.resolveBelow(relOpt->toString() + QStringLiteral("_c"));
                if (compiledOpt.has_value()) {
                    removeIfWithin(compiledOpt->toString(), m_gameAddonDir);
                }
            }
        }
        removeIfWithin(contentPath, m_contentAddonDir);
    }

    if (removed > 0) {
        context.info(QCoreApplication::translate(
            "ArtifactRollbackTracker",
            "Rolled back %1 half-finished artifact(s)").arg(removed));
    }

    return removed;
}

} // namespace Workflow::Common
