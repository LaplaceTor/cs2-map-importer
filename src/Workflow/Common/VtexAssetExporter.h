#pragma once

#include <QByteArray>
#include <QRect>
#include <QString>
#include <QStringList>

#include <optional>

#include "Core/Async/CancellationToken.h"
#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"

namespace Workflow::Common {

struct VtexExportRequest {
    QByteArray vtfBytes;
    QString sourceVtfLabel;
    QString targetVtexRelPath;
    Core::Path::FilesystemPath destContentDir;
    bool isNormalMap = false;
    std::optional<QRect> subrectCrop;
};

struct VtexExportOutput {
    QString vtexAbsPath;
    QStringList generatedFiles;      ///< All files written (PNG, optional MKS, VTEX)
    QStringList newlyCreatedFiles;   ///< Subset that did not exist on disk prior to export
    bool hasAlpha = false;
};

/**
 * @brief Shared VTF -> PNG (+ MKS) -> .vtex exporter supporting subrect crop, VTF_RSRC_SHEET
 *        atlases, multi-frame VTF animations, single-frame sprites, and normal maps.
 */
class VtexAssetExporter {
public:
    static Core::Result<VtexExportOutput> exportFromVtfBytes(
        const VtexExportRequest& request,
        const Core::Async::CancellationToken& token);
};

} // namespace Workflow::Common
