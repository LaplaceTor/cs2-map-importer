#pragma once

#include <QSet>
#include <QString>
#include <QStringList>

#include "Core/Path/FilesystemPath.h"
#include "Workflow/Common/ImportContext.h"

namespace Workflow::Common {

/**
 * @brief Tracks newly created content artifacts and compilable inputs across a workflow run,
 *        providing boundary-checked reverse-order rollback across both content and game addon dirs.
 */
class ArtifactRollbackTracker {
public:
    explicit ArtifactRollbackTracker(
        Core::Path::FilesystemPath contentAddonDir,
        Core::Path::FilesystemPath gameAddonDir = {});

    void recordCreatedFile(const QString& absPath);
    void addCompilableFile(const QString& absPath);

    const QStringList& createdFiles() const noexcept { return m_createdFiles; }
    const QStringList& compilableFiles() const noexcept { return m_compilableFiles; }

    /**
     * @brief Removes tracked newly created files (and matching compiled *_c files under gameAddonDir)
     *        in reverse creation order while enforcing expected base-directory boundaries.
     */
    int rollback(
        const ImportContext& context,
        const QStringList& extraCompiledGameFiles = {}) const;

private:
    Core::Path::FilesystemPath m_contentAddonDir;
    Core::Path::FilesystemPath m_gameAddonDir;
    QStringList m_createdFiles;
    QSet<QString> m_seenCreated;
    QStringList m_compilableFiles;
    QSet<QString> m_seenCompilable;
};

} // namespace Workflow::Common
