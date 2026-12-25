#include "Workflow/Common/VtexAssetExporter.h"

#include <QCoreApplication>
#include <QFileInfo>

#include "Core/Binary/BinaryReader.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/AtomicFile.h"
#include "Domain/Asset/AssetPath.h"
#include "Domain/Material/MaterialTextureSynthesizer.h"
#include "Domain/Material/TextureIO.h"
#include "Domain/Material/VtexBuilder.h"
#include "Domain/Material/VtfCodec.h"

namespace Workflow::Common {

namespace {

Core::Result<void> writeUtf8TextAtomic(
    const Core::Path::FilesystemPath& destPath,
    const QString& text,
    const Core::Path::FilesystemPath& expectedBaseDir)
{
    const Core::Error::ExecutionContext ctx{
        .stage = QStringLiteral("Writing VTEX/MKS asset file"),
        .targetPath = destPath.toString()
    };
    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<void> {
        Core::FileSystem::AtomicFile::writeAtomic(destPath.toString(), text.toUtf8(), expectedBaseDir);
        return Core::Result<void>::success();
    }, ctx);
}

} // namespace

Core::Result<VtexExportOutput> VtexAssetExporter::exportFromVtfBytes(
    const VtexExportRequest& request,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<VtexExportOutput>::cancelled();
    }
    if (request.targetVtexRelPath.isEmpty()) {
        return Core::Result<VtexExportOutput>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("VtexAssetExporter", "Empty target .vtex path"));
    }

    const auto vtfSpan = Core::Binary::asByteSpan(request.vtfBytes);
    auto headerRes = Domain::Material::VtfCodec::readHeaderFromMemory(vtfSpan, request.sourceVtfLabel);
    if (headerRes.isFailure()) {
        return Core::Result<VtexExportOutput>::failure(headerRes.error(), headerRes.message());
    }

    const Domain::Material::VtfHeaderInfo header = headerRes.value();
    const QString stemRelPath = Domain::Asset::AssetPath::replaceExtension(request.targetVtexRelPath, {});
    const QString stemFileName = QFileInfo(stemRelPath).fileName();

    VtexExportOutput output;
    auto recordWrite = [&](const Core::Path::FilesystemPath& path, bool existedBefore) {
        const QString s = path.toString();
        output.generatedFiles.append(s);
        if (!existedBefore) {
            output.newlyCreatedFiles.append(s);
        }
    };

    auto writePng = [&](const QString& relPngPath, const QImage& img) -> Core::Result<void> {
        const auto absOpt = request.destContentDir.resolveBelow(relPngPath);
        if (!absOpt.has_value()) {
            return Core::Result<void>::failure(
                Core::Error::ErrorCode::InvalidPath,
                QCoreApplication::translate("VtexAssetExporter", "Invalid texture output path: %1").arg(relPngPath));
        }
        const bool existedBefore = absOpt->exists();
        auto writeRes = Domain::Material::TextureIO::writeImage(*absOpt, img, request.destContentDir);
        if (writeRes.isFailure()) {
            return writeRes;
        }
        recordWrite(*absOpt, existedBefore);
        return Core::Result<void>::success();
    };

    auto writeText = [&](const QString& relTextPath, const QString& content) -> Core::Result<QString> {
        const auto absOpt = request.destContentDir.resolveBelow(relTextPath);
        if (!absOpt.has_value()) {
            return Core::Result<QString>::failure(
                Core::Error::ErrorCode::InvalidPath,
                QCoreApplication::translate("VtexAssetExporter", "Invalid asset output path: %1").arg(relTextPath));
        }
        const bool existedBefore = absOpt->exists();
        auto writeRes = writeUtf8TextAtomic(*absOpt, content, request.destContentDir);
        if (writeRes.isFailure()) {
            return Core::Result<QString>::failure(writeRes.error(), writeRes.message());
        }
        recordWrite(*absOpt, existedBefore);
        return Core::Result<QString>::success(absOpt->toString());
    };

    QString vtexInputRelPath;
    bool hasAlpha = false;
    bool handled = false;

    // 1. Subrect crop -> single cropped PNG
    if (request.subrectCrop.has_value() && request.subrectCrop->isValid()) {
        auto sliceRes = Domain::Material::VtfCodec::readSlice(vtfSpan, {}, request.sourceVtfLabel);
        if (sliceRes.isFailure()) {
            return Core::Result<VtexExportOutput>::failure(sliceRes.error(), sliceRes.message());
        }
        auto croppedRes = Domain::Material::MaterialTextureSynthesizer::cropSubrect(
            sliceRes.value(),
            request.subrectCrop->x(),
            request.subrectCrop->y(),
            request.subrectCrop->width(),
            request.subrectCrop->height(),
            token);
        if (!croppedRes.isSuccess()) {
            return croppedRes.propagateNonSuccess<VtexExportOutput>();
        }
        auto rgbaRes = Domain::Material::MaterialTextureSynthesizer::exportStraightRgba(
            croppedRes.value(), token);
        if (!rgbaRes.isSuccess()) {
            return rgbaRes.propagateNonSuccess<VtexExportOutput>();
        }
        hasAlpha = Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(rgbaRes.value());

        const QString pngRel = stemRelPath + QStringLiteral(".png");
        auto pngWriteRes = writePng(pngRel, rgbaRes.value());
        if (pngWriteRes.isFailure()) {
            return Core::Result<VtexExportOutput>::failure(pngWriteRes.error(), pngWriteRes.message());
        }
        vtexInputRelPath = pngRel;
        handled = true;
    }

    // 2. VTF_RSRC_SHEET sprite atlas -> PNG + .mks
    if (!handled && !request.isNormalMap && header.hasSheetResource) {
        auto sheetRes = Domain::Material::VtfCodec::readSheetFromMemory(vtfSpan, request.sourceVtfLabel);
        if (sheetRes.isSuccess() && sheetRes.value().has_value() && !sheetRes.value()->sequences.empty()) {
            auto frame0Res = Domain::Material::VtfCodec::readSlice(vtfSpan, {}, request.sourceVtfLabel);
            if (frame0Res.isFailure()) {
                return Core::Result<VtexExportOutput>::failure(frame0Res.error(), frame0Res.message());
            }
            auto rgbaRes = Domain::Material::MaterialTextureSynthesizer::exportStraightRgba(
                frame0Res.value(), token);
            if (!rgbaRes.isSuccess()) {
                return rgbaRes.propagateNonSuccess<VtexExportOutput>();
            }
            const QImage& rgbaImg = rgbaRes.value();
            hasAlpha = Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(rgbaImg);

            const QString pngRel = stemRelPath + QStringLiteral(".png");
            auto pngWriteRes = writePng(pngRel, rgbaImg);
            if (pngWriteRes.isFailure()) {
                return Core::Result<VtexExportOutput>::failure(pngWriteRes.error(), pngWriteRes.message());
            }

            auto mksRes = Domain::Material::VtexBuilder::buildSheetMks(
                stemFileName + QStringLiteral(".png"),
                rgbaImg.width(),
                rgbaImg.height(),
                *sheetRes.value());
            if (mksRes.isFailure()) {
                return Core::Result<VtexExportOutput>::failure(mksRes.error(), mksRes.message());
            }

            const QString mksRel = stemRelPath + QStringLiteral(".mks");
            auto mksWriteRes = writeText(mksRel, mksRes.value());
            if (mksWriteRes.isFailure()) {
                return Core::Result<VtexExportOutput>::failure(mksWriteRes.error(), mksWriteRes.message());
            }

            vtexInputRelPath = mksRel;
            handled = true;
        }
    }

    // 3. Multi-frame VTF (frameCount > 1) -> per-frame PNGs + .mks
    if (!handled && !request.isNormalMap && header.frameCount > 1) {
        QStringList frameFileNames;
        frameFileNames.reserve(header.frameCount);

        for (std::uint16_t f = 0; f < header.frameCount; ++f) {
            if (token.isCancelled()) {
                return Core::Result<VtexExportOutput>::cancelled();
            }
            Domain::Material::VtfSliceSelector sel;
            sel.frame = f;
            auto frameRes = Domain::Material::VtfCodec::readSlice(vtfSpan, sel, request.sourceVtfLabel);
            if (frameRes.isFailure()) {
                return Core::Result<VtexExportOutput>::failure(frameRes.error(), frameRes.message());
            }
            auto rgbaRes = Domain::Material::MaterialTextureSynthesizer::exportStraightRgba(
                frameRes.value(), token);
            if (!rgbaRes.isSuccess()) {
                return rgbaRes.propagateNonSuccess<VtexExportOutput>();
            }
            const QImage& rgbaImg = rgbaRes.value();
            if (!hasAlpha && Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(rgbaImg)) {
                hasAlpha = true;
            }

            const QString frameSuffix = QStringLiteral("_%1.png").arg(f, 3, 10, QLatin1Char('0'));
            const QString frameRelPath = stemRelPath + frameSuffix;
            auto pngWriteRes = writePng(frameRelPath, rgbaImg);
            if (pngWriteRes.isFailure()) {
                return Core::Result<VtexExportOutput>::failure(pngWriteRes.error(), pngWriteRes.message());
            }
            frameFileNames.append(stemFileName + frameSuffix);
        }

        auto mksRes = Domain::Material::VtexBuilder::buildMultiFrameMks(frameFileNames, true);
        if (mksRes.isFailure()) {
            return Core::Result<VtexExportOutput>::failure(mksRes.error(), mksRes.message());
        }

        const QString mksRel = stemRelPath + QStringLiteral(".mks");
        auto mksWriteRes = writeText(mksRel, mksRes.value());
        if (mksWriteRes.isFailure()) {
            return Core::Result<VtexExportOutput>::failure(mksWriteRes.error(), mksWriteRes.message());
        }

        vtexInputRelPath = mksRel;
        handled = true;
    }

    // 4. Single-frame VTF -> PNG
    if (!handled) {
        auto frame0Res = Domain::Material::VtfCodec::readSlice(vtfSpan, {}, request.sourceVtfLabel);
        if (frame0Res.isFailure()) {
            return Core::Result<VtexExportOutput>::failure(frame0Res.error(), frame0Res.message());
        }
        auto rgbaRes = Domain::Material::MaterialTextureSynthesizer::exportStraightRgba(
            frame0Res.value(), token);
        if (!rgbaRes.isSuccess()) {
            return rgbaRes.propagateNonSuccess<VtexExportOutput>();
        }
        const QImage& rgbaImg = rgbaRes.value();
        hasAlpha = Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(rgbaImg);

        const QString pngRel = stemRelPath + QStringLiteral(".png");
        auto pngWriteRes = writePng(pngRel, rgbaImg);
        if (pngWriteRes.isFailure()) {
            return Core::Result<VtexExportOutput>::failure(pngWriteRes.error(), pngWriteRes.message());
        }
        vtexInputRelPath = pngRel;
    }

    // 5. Build and write .vtex
    Domain::Material::VtexBuildRequest vtexReq;
    if (request.isNormalMap) {
        vtexReq.preset = Domain::Material::VtexPreset::NormalMap2D;
    } else {
        vtexReq.preset = hasAlpha
            ? Domain::Material::VtexPreset::Sprite2DAlpha
            : Domain::Material::VtexPreset::Sprite2DOpaque;
    }
    vtexReq.inputRelativePath = vtexInputRelPath;
    vtexReq.sourceVtfHeader = header;

    auto vtexRes = Domain::Material::VtexBuilder::buildVtex(vtexReq);
    if (vtexRes.isFailure()) {
        return Core::Result<VtexExportOutput>::failure(vtexRes.error(), vtexRes.message());
    }

    auto vtexWriteRes = writeText(request.targetVtexRelPath, vtexRes.value());
    if (vtexWriteRes.isFailure()) {
        return Core::Result<VtexExportOutput>::failure(vtexWriteRes.error(), vtexWriteRes.message());
    }

    output.vtexAbsPath = vtexWriteRes.value();
    output.hasAlpha = hasAlpha;
    return Core::Result<VtexExportOutput>::success(std::move(output));
}

} // namespace Workflow::Common
