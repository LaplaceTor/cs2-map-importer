#include "Workflow/Material/MaterialConvertWorkflow.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <span>
#include <utility>

#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/AtomicFile.h"
#include "Core/FileSystem/FileSystem.h"
#include "Domain/Asset/AssetLocateStrategy.h"
#include "Domain/Material/MaterialConvertTypes.h"
#include "Domain/Material/MaterialProxyCompiler.h"
#include "Domain/Material/MaterialTextureSynthesizer.h"
#include "Domain/Material/MaterialTranslator.h"
#include "Domain/Material/SkyboxCubeBuilder.h"
#include "Domain/Material/SkyboxTypes.h"
#include "Domain/Material/TextureIO.h"
#include "Domain/Material/VmtDocument.h"
#include "Domain/Material/VmtParser.h"
#include "Domain/Material/VtexBuilder.h"
#include "Domain/Material/VtfCodec.h"
#include "Domain/Package/PackArchive.h"
#include "Domain/Package/PackArchivePool.h"
#include "Domain/Package/VpkIndex.h"
#include "Domain/Tool/Cs2PathLayout.h"
#include "Domain/Tool/ResourceCompilerTool.h"

namespace Workflow::Material {

namespace {

struct SubrectCrop {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    bool isValid() const noexcept {
        return width > 0 && height > 0;
    }
};

struct LoadedAsset {
    Domain::Asset::AssetMatchKind kind = Domain::Asset::AssetMatchKind::NotFound;
    QByteArray bytes;
};

QString normalizeMaterialRelativePath(const QString& rawPath)
{
    QString norm = rawPath.trimmed();
    norm.replace(u'\\', u'/');
    while (norm.startsWith(u'/')) {
        norm.remove(0, 1);
    }
    norm = norm.toLower();
    if (norm.isEmpty()) {
        return {};
    }
    if (!norm.startsWith(QStringLiteral("materials/"))) {
        norm.prepend(QStringLiteral("materials/"));
    }
    if (!norm.endsWith(QStringLiteral(".vmt"))) {
        norm.append(QStringLiteral(".vmt"));
    }
    return norm;
}

QString normalizeSkyboxName(const QString& rawName)
{
    QString norm = rawName.trimmed();
    norm.replace(u'\\', u'/');
    while (norm.startsWith(u'/')) {
        norm.remove(0, 1);
    }
    norm = norm.toLower();
    if (norm.startsWith(QStringLiteral("materials/skybox/"))) {
        norm.remove(0, 17);
    } else if (norm.startsWith(QStringLiteral("skybox/"))) {
        norm.remove(0, 7);
    }
    if (norm.endsWith(QStringLiteral(".vmt"))) {
        norm.chop(4);
    } else if (norm.endsWith(QStringLiteral(".vmat"))) {
        norm.chop(5);
    }
    return norm;
}

QString vmtToVmatRelativePath(const QString& normalizedVmtPath)
{
    if (normalizedVmtPath.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)) {
        return normalizedVmtPath.left(normalizedVmtPath.size() - 4) + QStringLiteral(".vmat");
    }
    return normalizedVmtPath + QStringLiteral(".vmat");
}

QString vmtToVtexRelativePath(const QString& normalizedVmtPath)
{
    if (normalizedVmtPath.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)) {
        return normalizedVmtPath.left(normalizedVmtPath.size() - 4) + QStringLiteral(".vtex");
    }
    return normalizedVmtPath + QStringLiteral(".vtex");
}

QString vmtStemRelativePath(const QString& normalizedVmtPath)
{
    if (normalizedVmtPath.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)) {
        return normalizedVmtPath.left(normalizedVmtPath.size() - 4);
    }
    return normalizedVmtPath;
}

QString vtfAssetRelativePath(const QString& normalizedTexturePath)
{
    return QStringLiteral("materials/%1.vtf").arg(normalizedTexturePath);
}

QString insertSuffixBeforeExtension(const QString& relPath, const QString& suffix)
{
    const int dotIdx = relPath.lastIndexOf(u'.');
    const int slashIdx = relPath.lastIndexOf(u'/');
    if (dotIdx > slashIdx) {
        return relPath.left(dotIdx) + suffix + relPath.mid(dotIdx);
    }
    return relPath + suffix;
}

QString normalizeVmatRelativePath(const QString& rawPath)
{
    QString norm = rawPath.trimmed();
    norm.replace(u'\\', u'/');
    while (norm.startsWith(u'/')) {
        norm.remove(0, 1);
    }
    norm = norm.toLower();
    if (norm.isEmpty()) {
        return {};
    }
    if (!norm.startsWith(QStringLiteral("materials/"))) {
        norm.prepend(QStringLiteral("materials/"));
    }
    if (norm.endsWith(QStringLiteral(".vmt"))) {
        norm.chop(4);
    }
    if (!norm.endsWith(QStringLiteral(".vmat"))) {
        norm.append(QStringLiteral(".vmat"));
    }
    return norm;
}

QString vmatToLogicalVmtRelativePath(const QString& canonicalVmatRelPath)
{
    if (canonicalVmatRelPath.endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)) {
        return canonicalVmatRelPath.left(canonicalVmatRelPath.size() - 5) + QStringLiteral(".vmt");
    }
    return canonicalVmatRelPath + QStringLiteral(".vmt");
}

bool isConstantVectorValue(const QString& rawValue) noexcept
{
    const QString trimmed = rawValue.trimmed();
    if (trimmed.size() < 2) {
        return false;
    }
    const QChar first = trimmed.front();
    const QChar last = trimmed.back();
    return (first == u'[' && last == u']') || (first == u'{' && last == u'}');
}

QString normalizeReusedTextureRelPath(const QString& rawValue)
{
    QString norm = rawValue.trimmed();
    if (norm.isEmpty()) {
        return {};
    }
    norm.replace(u'\\', u'/');
    QString collapsed;
    collapsed.reserve(norm.size());
    bool prevSlash = false;
    for (const QChar ch : norm) {
        if (ch == u'/') {
            if (!prevSlash) {
                collapsed.append(ch);
            }
            prevSlash = true;
        } else {
            collapsed.append(ch);
            prevSlash = false;
        }
    }
    norm = std::move(collapsed);
    while (norm.startsWith(u'/')) {
        norm.remove(0, 1);
    }
    return norm.toLower();
}

bool isCs2DefaultTexturePath(const QString& normalizedRelPath) noexcept
{
    return normalizedRelPath.startsWith(QLatin1String("materials/default/"));
}

QString replaceExtensionWithPng(const QString& relPath, const QString& fallbackSuffixIfPng)
{
    const int dotIdx = relPath.lastIndexOf(u'.');
    const int slashIdx = relPath.lastIndexOf(u'/');
    if (dotIdx > slashIdx) {
        const QString ext = relPath.mid(dotIdx).toLower();
        if (ext == QLatin1String(".png")) {
            return relPath.left(dotIdx) + fallbackSuffixIfPng + QStringLiteral(".png");
        }
        return relPath.left(dotIdx) + QStringLiteral(".png");
    }
    return relPath + QStringLiteral(".png");
}

QString makeSuffixedPngPath(const QString& relPath, const QString& suffix)
{
    const QString basePng = replaceExtensionWithPng(relPath, suffix);
    const QString expectedEnding = suffix + QStringLiteral(".png");
    if (basePng.endsWith(expectedEnding, Qt::CaseInsensitive)) {
        return basePng;
    }
    return insertSuffixBeforeExtension(basePng, suffix);
}

QString firstLayer0TextureValue(
    const QHash<QString, QString>& layer0Textures,
    std::initializer_list<const char*> keys)
{
    for (const char* key : keys) {
        const auto it = layer0Textures.constFind(QString::fromLatin1(key));
        if (it != layer0Textures.constEnd()) {
            const QString val = it.value().trimmed();
            if (!val.isEmpty()) {
                return val;
            }
        }
    }
    return {};
}

QString vmtLayerSurfaceProp(const Domain::Material::VmtMaterial& vmt, int layerIndex)
{
    const QString key = (layerIndex == 1)
        ? QStringLiteral("$surfaceprop")
        : QStringLiteral("$surfaceprop%1").arg(layerIndex);
    QString sp = vmt.stringParam(key).trimmed();
    if (sp.isEmpty() && layerIndex > 1) {
        sp = vmt.stringParam(QStringLiteral("$surfaceprop")).trimmed();
    }
    return sp;
}

bool vmtLayerHasPhongExponentTexture(const Domain::Material::VmtMaterial& vmt, int layerIndex)
{
    const QString key = (layerIndex == 1)
        ? QStringLiteral("$phongexponenttexture")
        : QStringLiteral("$phongexponenttexture%1").arg(layerIndex);
    return !vmt.normalizedTexturePath(key).isEmpty();
}

bool vmtLayerHasSpecMask(const Domain::Material::VmtMaterial& vmt, int layerIndex)
{
    const QString envMaskKey = (layerIndex == 1)
        ? QStringLiteral("$envmapmask")
        : QStringLiteral("$envmapmask%1").arg(layerIndex);
    if (!vmt.normalizedTexturePath(envMaskKey).isEmpty()) {
        return true;
    }

    const QString normMaskKey = (layerIndex == 1)
        ? QStringLiteral("$normalmapalphaenvmapmask")
        : QStringLiteral("$normalmapalphaenvmapmask%1").arg(layerIndex);
    if (vmt.boolParam(normMaskKey)) {
        return true;
    }

    const QString baseEnvKey = (layerIndex == 1)
        ? QStringLiteral("$basealphaenvmapmask")
        : QStringLiteral("$basealphaenvmapmask%1").arg(layerIndex);
    const QString basePhongKey = (layerIndex == 1)
        ? QStringLiteral("$basemapalphaphongmask")
        : QStringLiteral("$basemapalphaphongmask%1").arg(layerIndex);
    return vmt.boolParam(baseEnvKey) || vmt.boolParam(basePhongKey);
}

QStringList parseMksFrameFileNames(const QByteArray& mksBytes)
{
    QStringList frames;
    const QString text = QString::fromUtf8(mksBytes);
    const QStringList lines = text.split(u'\n');
    for (QString line : lines) {
        const int commentIdx = line.indexOf(QStringLiteral("//"));
        if (commentIdx >= 0) {
            line.truncate(commentIdx);
        }
        line = line.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (!line.startsWith(QStringLiteral("frame"), Qt::CaseInsensitive)) {
            continue;
        }
        if (line.size() <= 5 || !line.at(5).isSpace()) {
            continue;
        }
        QString rest = line.mid(5).trimmed();
        if (rest.isEmpty()) {
            continue;
        }
        QString fileName;
        if (rest.startsWith(u'"')) {
            const int endQuote = rest.indexOf(u'"', 1);
            if (endQuote > 1) {
                fileName = rest.mid(1, endQuote - 1).trimmed();
            }
        } else {
            int wsIdx = 0;
            while (wsIdx < rest.size() && !rest.at(wsIdx).isSpace()) {
                ++wsIdx;
            }
            fileName = rest.left(wsIdx).trimmed();
        }
        if (!fileName.isEmpty()) {
            frames.append(fileName);
        }
    }
    return frames;
}

QString formatOptionalVec3(const std::optional<std::array<float, 3>>& vec)
{
    if (!vec.has_value()) {
        return QStringLiteral("none");
    }
    return QStringLiteral("%1,%2,%3")
        .arg(static_cast<double>((*vec)[0]), 0, 'f', 4)
        .arg(static_cast<double>((*vec)[1]), 0, 'f', 4)
        .arg(static_cast<double>((*vec)[2]), 0, 'f', 4);
}

QString formatOptionalTransform(const std::optional<Domain::Material::VmtTransform>& t)
{
    if (!t.has_value() || t->isIdentity()) {
        return QStringLiteral("id");
    }
    return QStringLiteral("%1,%2;%3,%4;%5;%6,%7")
        .arg(static_cast<double>(t->center[0]), 0, 'f', 4)
        .arg(static_cast<double>(t->center[1]), 0, 'f', 4)
        .arg(static_cast<double>(t->scale[0]), 0, 'f', 4)
        .arg(static_cast<double>(t->scale[1]), 0, 'f', 4)
        .arg(static_cast<double>(t->rotateDeg), 0, 'f', 4)
        .arg(static_cast<double>(t->translate[0]), 0, 'f', 4)
        .arg(static_cast<double>(t->translate[1]), 0, 'f', 4);
}

QString buildExportCacheKey(
    const Domain::Material::TextureExportItem& item,
    const std::optional<SubrectCrop>& crop)
{
    QString key = QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8")
        .arg(item.sourceVtfPath)
        .arg(item.secondaryVtfPath)
        .arg(static_cast<int>(item.flavor))
        .arg(static_cast<int>(item.sourceChannel))
        .arg(formatOptionalVec3(item.envmapTint))
        .arg(item.isMetallic ? 1 : 0)
        .arg(formatOptionalVec3(item.linearTint))
        .arg(formatOptionalTransform(item.secondaryTransform));

    if (crop.has_value() && crop->isValid()) {
        key += QStringLiteral("|crop:%1,%2,%3,%4")
            .arg(crop->x)
            .arg(crop->y)
            .arg(crop->width)
            .arg(crop->height);
    }
    return key;
}

Domain::Material::UvTransform2D toUvTransform2D(const std::optional<Domain::Material::VmtTransform>& vmtTransform)
{
    Domain::Material::UvTransform2D uv;
    if (vmtTransform.has_value()) {
        uv.center = vmtTransform->center;
        uv.scale = vmtTransform->scale;
        uv.rotateDeg = vmtTransform->rotateDeg;
        uv.translate = vmtTransform->translate;
    }
    return uv;
}

void cleanupNewlyCreatedFiles(
    const QStringList& newlyCreatedFiles,
    const Core::Path::FilesystemPath& expectedBaseDir,
    const Common::ImportContext& context)
{
    int removed = 0;
    for (const QString& path : newlyCreatedFiles) {
        if (!expectedBaseDir.isEmpty() && !Core::Path::FilesystemPath(path).isSubpathOf(expectedBaseDir)) {
            context.warning(QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping rollback cleanup of file outside destination directory: %1").arg(path));
            continue;
        }
        QFile file(path);
        if (file.exists()) {
            if (file.remove()) {
                ++removed;
            } else {
                context.warning(QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Failed to remove newly created artifact during rollback: %1 (%2)")
                    .arg(path, file.errorString()));
            }
        }
    }
    if (removed > 0) {
        context.info(QCoreApplication::translate(
            "MaterialConvertWorkflow",
            "Rolled back %1 newly created file(s)").arg(removed));
    }
}

class MaterialWorkflowSession {
public:
    MaterialWorkflowSession(
        const MaterialConvertOptions& options,
        Domain::Package::PackArchivePool& pool,
        const Common::ImportContext& context,
        MaterialConvertResult& result)
        : m_options(options)
        , m_pool(pool)
        , m_context(context)
        , m_result(result)
    {
    }

    Core::Result<LoadedAsset> locateAndReadAsset(const QString& relativePath, bool checkCs2Native)
    {
        QString normalizedKey = relativePath.trimmed().toLower();
        normalizedKey.replace(u'\\', u'/');
        while (normalizedKey.startsWith(u'/')) {
            normalizedKey.remove(0, 1);
        }

        const Domain::Package::VpkIndex* effectiveCs2Index =
            (checkCs2Native && !m_options.overwriteNativeAssets) ? m_options.cs2Index.get() : nullptr;

        if (effectiveCs2Index && effectiveCs2Index->hasCs2NativeAsset(normalizedKey)) {
            return Core::Result<LoadedAsset>::success(LoadedAsset{Domain::Asset::AssetMatchKind::NativeCs2, {}});
        }

        auto readLoosePath = [](const Core::Path::FilesystemPath& filePath) -> Core::Result<LoadedAsset> {
            Core::Error::ExecutionContext readCtx{
                .stage = QStringLiteral("Reading loose asset"),
                .resourcePath = filePath.toString()
            };
            auto bytesRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<QByteArray> {
                return Core::Result<QByteArray>::success(
                    Core::FileSystem::FileSystem::readAll(filePath.toString()));
            }, readCtx);
            if (bytesRes.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled(bytesRes.message());
            }
            if (bytesRes.isFailure()) {
                return Core::Result<LoadedAsset>::failure(bytesRes.error(), bytesRes.message());
            }
            return Core::Result<LoadedAsset>::success(
                LoadedAsset{Domain::Asset::AssetMatchKind::LooseFile, std::move(bytesRes.value())});
        };

        if (const auto overrideIt = m_options.directAssetOverrides.constFind(normalizedKey);
            overrideIt != m_options.directAssetOverrides.constEnd() && overrideIt.value().exists()) {
            return readLoosePath(overrideIt.value());
        }

        // Priority 1: Local virtual Source 1 roots (parent dirs of external "materials/" hierarchies)
        for (const auto& localRoot : m_options.localSearchRoots) {
            if (m_context.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled(
                    QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
            }
            const auto resolvedOpt = localRoot.resolveBelow(normalizedKey);
            if (resolvedOpt.has_value() && resolvedOpt->exists()) {
                return readLoosePath(*resolvedOpt);
            }
        }

        // Priority 2: Virtual "materials/" roots for loose files outside any "materials/" hierarchy
        if (normalizedKey.startsWith(QStringLiteral("materials/"))
            && !m_options.virtualMaterialRoots.empty()) {
            const QString subRel = normalizedKey.mid(10);
            if (!subRel.isEmpty()) {
                for (const auto& vRoot : m_options.virtualMaterialRoots) {
                    if (m_context.isCancelled()) {
                        return Core::Result<LoadedAsset>::cancelled(
                            QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
                    }
                    const auto resolvedOpt = vRoot.resolveBelow(subRel);
                    if (resolvedOpt.has_value() && resolvedOpt->exists()) {
                        return readLoosePath(*resolvedOpt);
                    }
                }
            }
        }

        // Priority 2.5: Extra pack archives (e.g., source .bsp embedded Pakfiles) before Source 1 targets
        for (const auto& packPath : m_options.extraPackArchives) {
            if (m_context.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled(
                    QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
            }
            if (packPath.isEmpty() || !packPath.exists()) {
                continue;
            }
            const QString packKey = packPath.toString().toLower();
            if (m_failedExtraPacks.contains(packKey)) {
                continue;
            }

            auto archiveRes = m_pool.getOrOpen(packPath, m_context.token());
            if (archiveRes.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled(archiveRes.message());
            }
            if (archiveRes.isFailure()) {
                m_failedExtraPacks.insert(packKey);
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Unable to open embedded pack archive '%1' (%2); falling back to Source 1 search targets")
                    .arg(packPath.toString(), archiveRes.message());
                m_result.warnings.append(warn);
                m_context.warning(warn);
                continue;
            }

            auto hasRes = archiveRes.value()->hasEntry(normalizedKey, m_context.token());
            if (hasRes.isCancelled()) {
                return Core::Result<LoadedAsset>::cancelled(hasRes.message());
            }
            if (hasRes.isFailure()) {
                continue;
            }
            if (hasRes.value()) {
                auto entryRes = archiveRes.value()->readEntry(normalizedKey);
                if (entryRes.isCancelled()) {
                    return Core::Result<LoadedAsset>::cancelled(entryRes.message());
                }
                if (entryRes.isFailure()) {
                    return Core::Result<LoadedAsset>::failure(entryRes.error(), entryRes.message());
                }
                const auto& rawBytes = entryRes.value();
                QByteArray byteArray(
                    reinterpret_cast<const char*>(rawBytes.data()),
                    static_cast<qsizetype>(rawBytes.size()));
                return Core::Result<LoadedAsset>::success(
                    LoadedAsset{Domain::Asset::AssetMatchKind::PackEntry, std::move(byteArray)});
            }
        }

        // Priority 3: Configured Source 1 search targets (directories + VPKs)
        auto locateRes = Domain::Asset::AssetLocateStrategy::locate(
            relativePath,
            m_options.searchTargets,
            m_pool,
            m_options.vpkIndex.get(),
            effectiveCs2Index,
            m_context.token());

        if (locateRes.isCancelled()) {
            return Core::Result<LoadedAsset>::cancelled(locateRes.message());
        }
        if (locateRes.isFailure()) {
            return Core::Result<LoadedAsset>::failure(locateRes.error(), locateRes.message());
        }

        const auto& outcome = locateRes.value();
        if (outcome.kind == Domain::Asset::AssetMatchKind::NativeCs2
            || outcome.kind == Domain::Asset::AssetMatchKind::NotFound
            || !outcome.location.has_value()) {
            return Core::Result<LoadedAsset>::success(LoadedAsset{outcome.kind, {}});
        }

        const auto& loc = *outcome.location;
        if (!loc.isInsidePack) {
            return readLoosePath(loc.looseFilePath);
        }

        auto archiveRes = m_pool.getOrOpen(loc.sourceTargetPath, m_context.token());
        if (archiveRes.isCancelled()) {
            return Core::Result<LoadedAsset>::cancelled(archiveRes.message());
        }
        if (archiveRes.isFailure()) {
            return Core::Result<LoadedAsset>::failure(archiveRes.error(), archiveRes.message());
        }

        auto entryRes = archiveRes.value()->readEntry(loc.relativePath);
        if (entryRes.isCancelled()) {
            return Core::Result<LoadedAsset>::cancelled(entryRes.message());
        }
        if (entryRes.isFailure()) {
            return Core::Result<LoadedAsset>::failure(entryRes.error(), entryRes.message());
        }

        const auto& rawBytes = entryRes.value();
        QByteArray byteArray(
            reinterpret_cast<const char*>(rawBytes.data()),
            static_cast<qsizetype>(rawBytes.size()));
        return Core::Result<LoadedAsset>::success(LoadedAsset{outcome.kind, std::move(byteArray)});
    }

    Core::Result<Core::Path::FilesystemPath> resolveDestPath(const QString& relPath)
    {
        auto resolvedOpt = m_options.destContentDir.resolveBelow(relPath);
        if (!resolvedOpt.has_value()) {
            return Core::Result<Core::Path::FilesystemPath>::failure(
                Core::Error::ErrorCode::InvalidPath,
                QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Destination path traverses outside content directory: %1").arg(relPath),
                relPath);
        }
        return Core::Result<Core::Path::FilesystemPath>::success(*resolvedOpt);
    }

    Core::Result<QString> writePngFile(const QString& relPngPath, const QImage& image)
    {
        auto targetRes = resolveDestPath(relPngPath);
        if (targetRes.isFailure()) {
            return Core::Result<QString>::failure(targetRes.error(), targetRes.message());
        }
        const Core::Path::FilesystemPath targetPath = targetRes.value();
        const bool existedBefore = targetPath.exists();

        Core::Error::ExecutionContext dirCtx{
            .stage = QStringLiteral("Creating texture output directory"),
            .targetPath = targetPath.parentPath().toString()
        };
        auto dirRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<void> {
            Core::FileSystem::FileSystem::createDirectory(targetPath.parentPath().toString());
            return Core::Result<void>::success();
        }, dirCtx);
        if (dirRes.isFailure()) {
            return Core::Result<QString>::failure(dirRes.error(), dirRes.message());
        }

        auto writeRes = Domain::Material::TextureIO::writeImage(targetPath, image, m_options.destContentDir);
        if (writeRes.isFailure()) {
            return Core::Result<QString>::failure(writeRes.error(), writeRes.message());
        }

        recordGeneratedFile(targetPath.toString(), !existedBefore);
        return Core::Result<QString>::success(targetPath.toString());
    }

    Core::Result<QString> writeTextFile(const QString& relPath, const QString& textContent)
    {
        auto targetRes = resolveDestPath(relPath);
        if (targetRes.isFailure()) {
            return Core::Result<QString>::failure(targetRes.error(), targetRes.message());
        }
        const Core::Path::FilesystemPath targetPath = targetRes.value();
        const bool existedBefore = targetPath.exists();

        Core::Error::ExecutionContext writeCtx{
            .stage = QStringLiteral("Writing material asset file"),
            .targetPath = targetPath.toString()
        };
        auto writeRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<void> {
            Core::FileSystem::FileSystem::createDirectory(targetPath.parentPath().toString());
            Core::FileSystem::AtomicFile::writeAtomic(
                targetPath.toString(),
                textContent.toUtf8(),
                m_options.destContentDir);
            return Core::Result<void>::success();
        }, writeCtx);

        if (writeRes.isFailure()) {
            return Core::Result<QString>::failure(writeRes.error(), writeRes.message());
        }

        recordGeneratedFile(targetPath.toString(), !existedBefore);
        return Core::Result<QString>::success(targetPath.toString());
    }

    Core::Result<void> probeVtf(
        const QString& normalizedVtfPath,
        const std::optional<SubrectCrop>& crop,
        QHash<QString, Domain::Material::VtfProbeInfo>& outProbes)
    {
        if (normalizedVtfPath.isEmpty()) {
            return Core::Result<void>::success();
        }
        if (!crop.has_value()) {
            const auto cached = m_vtfProbeCache.constFind(normalizedVtfPath);
            if (cached != m_vtfProbeCache.constEnd()) {
                outProbes.insert(normalizedVtfPath, cached.value());
                return Core::Result<void>::success();
            }
        }

        auto loadedRes = locateAndReadAsset(vtfAssetRelativePath(normalizedVtfPath), /*checkCs2Native=*/false);
        if (loadedRes.isCancelled()) {
            return Core::Result<void>::cancelled(loadedRes.message());
        }
        if (loadedRes.isFailure() || loadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
            return Core::Result<void>::success();
        }

        const QByteArray& bytes = loadedRes.value().bytes;
        const std::span<const std::byte> dataSpan(
            reinterpret_cast<const std::byte*>(bytes.constData()),
            static_cast<std::size_t>(bytes.size()));

        auto headerRes = Domain::Material::VtfCodec::readHeaderFromMemory(dataSpan, normalizedVtfPath);
        if (headerRes.isFailure()) {
            return Core::Result<void>::success();
        }

        Domain::Material::VtfProbeInfo probe;
        probe.header = headerRes.value();
        if (probe.header->hasAlphaChannel) {
            auto imgRes = Domain::Material::VtfCodec::readSlice(dataSpan, {}, normalizedVtfPath);
            if (imgRes.isSuccess()) {
                QImage img = imgRes.value();
                if (crop.has_value() && crop->isValid()) {
                    auto cropRes = Domain::Material::MaterialTextureSynthesizer::cropSubrect(
                        img, crop->x, crop->y, crop->width, crop->height, m_context.token());
                    if (cropRes.isCancelled()) {
                        return Core::Result<void>::cancelled(cropRes.message());
                    }
                    if (cropRes.isSuccess()) {
                        img = std::move(cropRes.value());
                    }
                }
                probe.hasNonOpaqueAlpha = Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(img);
            }
        }

        if (!crop.has_value()) {
            m_vtfProbeCache.insert(normalizedVtfPath, probe);
        }
        outProbes.insert(normalizedVtfPath, probe);
        return Core::Result<void>::success();
    }

    Core::Result<QImage> decodeVtfFrame0(const QString& normalizedVtfPath)
    {
        auto loadedRes = locateAndReadAsset(vtfAssetRelativePath(normalizedVtfPath), /*checkCs2Native=*/false);
        if (loadedRes.isCancelled()) {
            return Core::Result<QImage>::cancelled(loadedRes.message());
        }
        if (loadedRes.isFailure()) {
            return Core::Result<QImage>::failure(loadedRes.error(), loadedRes.message());
        }
        if (loadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
            const QString localRoots = formatSearchedLocalRoots();
            const QString details = localRoots.isEmpty()
                ? normalizedVtfPath
                : QStringLiteral("%1 (searched local roots: %2)").arg(normalizedVtfPath, localRoots);
            if (!localRoots.isEmpty() && m_context.loggingContext()) {
                m_context.loggingContext()->debug(
                    QStringLiteral("VTF '%1' not found; searched local roots: %2")
                        .arg(vtfAssetRelativePath(normalizedVtfPath), localRoots));
            }
            return Core::Result<QImage>::failure(
                Core::Error::ErrorCode::FileNotFound,
                QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "VTF texture not found: %1").arg(vtfAssetRelativePath(normalizedVtfPath)),
                details);
        }

        const QByteArray& bytes = loadedRes.value().bytes;
        const std::span<const std::byte> dataSpan(
            reinterpret_cast<const std::byte*>(bytes.constData()),
            static_cast<std::size_t>(bytes.size()));
        return Domain::Material::VtfCodec::readSlice(dataSpan, {}, normalizedVtfPath);
    }

    Core::Result<QString> exportPlannedTexture(
        const Domain::Material::TextureExportItem& item,
        const std::optional<SubrectCrop>& crop)
    {
        if (m_context.isCancelled()) {
            return Core::Result<QString>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        const QString cacheKey = buildExportCacheKey(item, crop);
        const auto cachedIt = m_exportedTextureCache.constFind(cacheKey);
        if (cachedIt != m_exportedTextureCache.constEnd()) {
            return Core::Result<QString>::success(cachedIt.value());
        }

        auto srcRes = decodeVtfFrame0(item.sourceVtfPath);
        if (srcRes.isCancelled()) {
            return Core::Result<QString>::cancelled(srcRes.message());
        }
        if (srcRes.isFailure()) {
            return Core::Result<QString>::failure(srcRes.error(), srcRes.message());
        }

        QImage srcImg = std::move(srcRes.value());
        if (crop.has_value() && crop->isValid()) {
            auto cropRes = Domain::Material::MaterialTextureSynthesizer::cropSubrect(
                srcImg, crop->x, crop->y, crop->width, crop->height, m_context.token());
            if (cropRes.isCancelled()) {
                return Core::Result<QString>::cancelled(cropRes.message());
            }
            if (cropRes.isFailure()) {
                return Core::Result<QString>::failure(cropRes.error(), cropRes.message());
            }
            srcImg = std::move(cropRes.value());
        }

        using Flavor = Domain::Material::TextureExportFlavor;
        using Synth = Domain::Material::MaterialTextureSynthesizer;
        Core::Result<QImage> synthRes = Core::Result<QImage>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("MaterialConvertWorkflow", "Unsupported texture export flavor"));

        switch (item.flavor) {
        case Flavor::OpaqueColor:
        case Flavor::NormalDirectX:
        case Flavor::LinearPassThrough:
            synthRes = Synth::exportOpaqueColor(srcImg, m_context.token());
            break;

        case Flavor::StraightRgba:
            synthRes = Synth::exportStraightRgba(srcImg, m_context.token());
            break;

        case Flavor::AlphaMask:
            synthRes = Synth::extractAlphaMask(srcImg, m_context.token());
            break;

        case Flavor::SsbumpToNormal:
            synthRes = Synth::convertSsbumpToNormal(srcImg, m_context.token());
            break;

        case Flavor::RoughnessFromSpecMask:
            synthRes = Synth::synthesizeRoughnessFromSpecMask(
                srcImg, item.sourceChannel, item.envmapTint, item.isMetallic, m_context.token());
            break;

        case Flavor::RoughnessFromPhongExp:
            synthRes = Synth::synthesizeRoughnessFromPhongExponentTexture(srcImg, m_context.token());
            break;

        case Flavor::MetalnessFromSpecMask:
            synthRes = Synth::synthesizeMetalnessFromSpecMask(
                srcImg, item.sourceChannel, item.envmapTint, m_context.token());
            break;

        case Flavor::ChannelMask:
            synthRes = Synth::extractChannelMask(srcImg, item.sourceChannel, m_context.token());
            break;

        case Flavor::LuminanceMask:
            synthRes = Synth::extractLuminanceMask(srcImg, m_context.token());
            break;

        case Flavor::LinearTintedColor: {
            const std::array<float, 3> tint = item.linearTint.value_or(std::array<float, 3>{1.0f, 1.0f, 1.0f});
            synthRes = Synth::bakeLinearTint(srcImg, tint, false, m_context.token());
            break;
        }

        case Flavor::TwoTextureCombine: {
            auto secRes = decodeVtfFrame0(item.secondaryVtfPath);
            if (secRes.isCancelled()) {
                return Core::Result<QString>::cancelled(secRes.message());
            }
            if (secRes.isFailure()) {
                return Core::Result<QString>::failure(secRes.error(), secRes.message());
            }
            auto combRes = Synth::combineTwoTextures(
                srcImg,
                secRes.value(),
                toUvTransform2D(item.secondaryTransform),
                m_context.token());
            if (combRes.isCancelled()) {
                return Core::Result<QString>::cancelled(combRes.message());
            }
            if (combRes.isFailure()) {
                return Core::Result<QString>::failure(combRes.error(), combRes.message());
            }
            synthRes = Core::Result<QImage>::success(std::move(combRes.value().colorImage));
            break;
        }

        case Flavor::AnimatedColorAtlas:
        case Flavor::AnimatedAlphaAtlas:
            // Handled via exportAnimatedAtlas() in processRegularMaterial().
            break;
        }

        if (synthRes.isCancelled()) {
            return Core::Result<QString>::cancelled(synthRes.message());
        }
        if (synthRes.isFailure()) {
            return Core::Result<QString>::failure(synthRes.error(), synthRes.message());
        }

        QString targetRelPng = item.targetRelativePngPath;
        if (crop.has_value() && crop->isValid()) {
            const QString cropSuffix = QStringLiteral("_subrect_%1_%2_%3_%4")
                .arg(crop->x).arg(crop->y).arg(crop->width).arg(crop->height);
            targetRelPng = insertSuffixBeforeExtension(targetRelPng, cropSuffix);
        }

        // Disambiguate if another distinct flavor/parameter variant already claimed the same PNG path.
        const auto existingKeyIt = m_writtenPngKeyByPath.constFind(targetRelPng);
        if (existingKeyIt != m_writtenPngKeyByPath.constEnd() && existingKeyIt.value() != cacheKey) {
            const QByteArray digest = QCryptographicHash::hash(cacheKey.toUtf8(), QCryptographicHash::Sha1).toHex();
            const QString hashSuffix = QStringLiteral("_") + QString::fromLatin1(digest.left(8));
            targetRelPng = insertSuffixBeforeExtension(targetRelPng, hashSuffix);
        }

        auto writeRes = writePngFile(targetRelPng, synthRes.value());
        if (writeRes.isFailure()) {
            return Core::Result<QString>::failure(writeRes.error(), writeRes.message());
        }

        m_exportedTextureCache.insert(cacheKey, targetRelPng);
        m_writtenPngKeyByPath.insert(targetRelPng, cacheKey);
        return Core::Result<QString>::success(targetRelPng);
    }

    struct CachedAtlasExport {
        QString colorAtlasRelPath;
        QString alphaAtlasRelPath;
        Domain::Material::TextureAtlasFrameInfo frameInfo;
        bool alphaChecked = false;
    };

    Core::Result<CachedAtlasExport> exportAnimatedAtlas(
        const QString& sourceVtfPath,
        const QString& requestedColorRelPng,
        const QString& requestedAlphaRelPng,
        bool wantAlphaAtlas,
        const std::optional<SubrectCrop>& crop)
    {
        if (m_context.isCancelled()) {
            return Core::Result<CachedAtlasExport>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        QString atlasCacheKey = sourceVtfPath;
        if (crop.has_value() && crop->isValid()) {
            atlasCacheKey += QStringLiteral("|crop:%1,%2,%3,%4")
                .arg(crop->x).arg(crop->y).arg(crop->width).arg(crop->height);
        }

        const auto cachedIt = m_exportedAtlasCache.constFind(atlasCacheKey);
        if (cachedIt != m_exportedAtlasCache.constEnd()
            && (!wantAlphaAtlas || cachedIt.value().alphaChecked)) {
            return Core::Result<CachedAtlasExport>::success(cachedIt.value());
        }

        auto loadedRes = locateAndReadAsset(vtfAssetRelativePath(sourceVtfPath), /*checkCs2Native=*/false);
        if (loadedRes.isCancelled()) {
            return Core::Result<CachedAtlasExport>::cancelled(loadedRes.message());
        }
        if (loadedRes.isFailure()) {
            return Core::Result<CachedAtlasExport>::failure(loadedRes.error(), loadedRes.message());
        }
        if (loadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
            const QString localRoots = formatSearchedLocalRoots();
            const QString details = localRoots.isEmpty()
                ? sourceVtfPath
                : QStringLiteral("%1 (searched local roots: %2)").arg(sourceVtfPath, localRoots);
            if (!localRoots.isEmpty() && m_context.loggingContext()) {
                m_context.loggingContext()->debug(
                    QStringLiteral("VTF '%1' not found; searched local roots: %2")
                        .arg(vtfAssetRelativePath(sourceVtfPath), localRoots));
            }
            return Core::Result<CachedAtlasExport>::failure(
                Core::Error::ErrorCode::FileNotFound,
                QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "VTF texture not found: %1").arg(vtfAssetRelativePath(sourceVtfPath)),
                details);
        }

        const QByteArray& bytes = loadedRes.value().bytes;
        const std::span<const std::byte> dataSpan(
            reinterpret_cast<const std::byte*>(bytes.constData()),
            static_cast<std::size_t>(bytes.size()));

        auto headerRes = Domain::Material::VtfCodec::readHeaderFromMemory(dataSpan, sourceVtfPath);
        if (headerRes.isFailure()) {
            return Core::Result<CachedAtlasExport>::failure(headerRes.error(), headerRes.message());
        }

        const std::uint16_t frameCount = headerRes.value().frameCount > 0 ? headerRes.value().frameCount : 1;
        QVector<QImage> frames;
        frames.reserve(frameCount);

        for (std::uint16_t f = 0; f < frameCount; ++f) {
            if (m_context.isCancelled()) {
                return Core::Result<CachedAtlasExport>::cancelled(
                    QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
            }

            Domain::Material::VtfSliceSelector sel;
            sel.frame = f;
            auto frameRes = Domain::Material::VtfCodec::readSlice(dataSpan, sel, sourceVtfPath);
            if (frameRes.isFailure()) {
                return Core::Result<CachedAtlasExport>::failure(frameRes.error(), frameRes.message());
            }

            QImage frameImg = std::move(frameRes.value());
            if (crop.has_value() && crop->isValid()) {
                auto cropRes = Domain::Material::MaterialTextureSynthesizer::cropSubrect(
                    frameImg, crop->x, crop->y, crop->width, crop->height, m_context.token());
                if (cropRes.isCancelled()) {
                    return Core::Result<CachedAtlasExport>::cancelled(cropRes.message());
                }
                if (cropRes.isFailure()) {
                    return Core::Result<CachedAtlasExport>::failure(cropRes.error(), cropRes.message());
                }
                frameImg = std::move(cropRes.value());
            }

            frames.push_back(std::move(frameImg));
        }

        auto atlasRes = Domain::Material::MaterialTextureSynthesizer::synthesizeUniformGridAtlas(
            frames, wantAlphaAtlas, m_context.token());
        if (atlasRes.isCancelled()) {
            return Core::Result<CachedAtlasExport>::cancelled(atlasRes.message());
        }
        if (atlasRes.isFailure()) {
            return Core::Result<CachedAtlasExport>::failure(atlasRes.error(), atlasRes.message());
        }

        const auto& atlas = atlasRes.value();

        QString colorRelPng = !requestedColorRelPng.isEmpty()
            ? requestedColorRelPng
            : QStringLiteral("materials/%1_atlas.png").arg(sourceVtfPath);
        QString alphaRelPng = !requestedAlphaRelPng.isEmpty()
            ? requestedAlphaRelPng
            : QStringLiteral("materials/%1_atlas_trans.png").arg(sourceVtfPath);

        if (crop.has_value() && crop->isValid()) {
            const QString cropSuffix = QStringLiteral("_subrect_%1_%2_%3_%4")
                .arg(crop->x).arg(crop->y).arg(crop->width).arg(crop->height);
            colorRelPng = insertSuffixBeforeExtension(colorRelPng, cropSuffix);
            alphaRelPng = insertSuffixBeforeExtension(alphaRelPng, cropSuffix);
        }

        const bool colorAlreadyWritten = (cachedIt != m_exportedAtlasCache.constEnd()
            && !cachedIt.value().colorAtlasRelPath.isEmpty());
        if (!colorAlreadyWritten) {
            auto colorWriteRes = writePngFile(colorRelPng, atlas.colorAtlas);
            if (colorWriteRes.isFailure()) {
                return Core::Result<CachedAtlasExport>::failure(colorWriteRes.error(), colorWriteRes.message());
            }
        } else {
            colorRelPng = cachedIt.value().colorAtlasRelPath;
        }

        QString writtenAlphaRelPng;
        if (wantAlphaAtlas && atlas.alphaAtlas.has_value()) {
            auto alphaWriteRes = writePngFile(alphaRelPng, *atlas.alphaAtlas);
            if (alphaWriteRes.isFailure()) {
                return Core::Result<CachedAtlasExport>::failure(alphaWriteRes.error(), alphaWriteRes.message());
            }
            writtenAlphaRelPng = alphaRelPng;
        }

        CachedAtlasExport entry;
        entry.colorAtlasRelPath = colorRelPng;
        entry.alphaAtlasRelPath = writtenAlphaRelPng;
        entry.frameInfo = Domain::Material::TextureAtlasFrameInfo{
            atlas.cols,
            atlas.rows,
            atlas.cellCount
        };
        entry.alphaChecked = wantAlphaAtlas;

        m_exportedAtlasCache.insert(atlasCacheKey, entry);
        return Core::Result<CachedAtlasExport>::success(std::move(entry));
    }

    Core::Result<void> convertExplicitSpriteParsed(
        const QString& vmtRelPath,
        const Domain::Material::VmtMaterial& vmt)
    {
        const QString baseVtf = vmt.normalizedTexturePath(QStringLiteral("$basetexture"));
        if (baseVtf.isEmpty()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Explicit sprite material '%1' is missing $basetexture").arg(vmtRelPath);
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        auto vtfLoadedRes = locateAndReadAsset(vtfAssetRelativePath(baseVtf), /*checkCs2Native=*/false);
        if (vtfLoadedRes.isCancelled()) {
            return Core::Result<void>::cancelled(vtfLoadedRes.message());
        }
        if (vtfLoadedRes.isFailure() || vtfLoadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
            const QString localRoots = formatSearchedLocalRoots();
            if (!localRoots.isEmpty() && m_context.loggingContext()) {
                m_context.loggingContext()->debug(
                    QStringLiteral("Sprite VTF '%1' not found; searched local roots: %2")
                        .arg(vtfAssetRelativePath(baseVtf), localRoots));
            }
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to locate VTF '%1' for explicit sprite '%2'")
                .arg(vtfAssetRelativePath(baseVtf), vmtRelPath);
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        const QByteArray& vtfBytes = vtfLoadedRes.value().bytes;
        const std::span<const std::byte> vtfSpan(
            reinterpret_cast<const std::byte*>(vtfBytes.constData()),
            static_cast<std::size_t>(vtfBytes.size()));

        auto headerRes = Domain::Material::VtfCodec::readHeaderFromMemory(vtfSpan, baseVtf);
        if (headerRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to read VTF header '%1' for sprite '%2': %3")
                .arg(baseVtf, vmtRelPath, headerRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        const Domain::Material::VtfHeaderInfo header = headerRes.value();
        const QString stemRelPath = vmtStemRelativePath(vmtRelPath);
        const QString vtexRelPath = vmtToVtexRelativePath(vmtRelPath);
        const QString stemFileName = QFileInfo(stemRelPath).fileName();

        QString vtexInputRelPath;
        bool hasAlpha = false;

        // Track B.1: Sheet resource (VTF_RSRC_SHEET)
        bool handledAsSheet = false;
        if (header.hasSheetResource) {
            auto sheetRes = Domain::Material::VtfCodec::readSheetFromMemory(vtfSpan, baseVtf);
            if (sheetRes.isSuccess() && sheetRes.value().has_value() && !sheetRes.value()->sequences.empty()) {
                auto frame0Res = Domain::Material::VtfCodec::readSlice(vtfSpan, {}, baseVtf);
                if (frame0Res.isFailure()) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to decode sheet VTF '%1': %2").arg(baseVtf, frame0Res.message());
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    return Core::Result<void>::success();
                }

                auto rgbaRes = Domain::Material::MaterialTextureSynthesizer::exportStraightRgba(
                    frame0Res.value(), m_context.token());
                if (rgbaRes.isCancelled()) {
                    return Core::Result<void>::cancelled(rgbaRes.message());
                }
                if (rgbaRes.isFailure()) {
                    m_result.errors.append(rgbaRes.message());
                    m_result.failedCount += 1;
                    m_context.warning(rgbaRes.message());
                    return Core::Result<void>::success();
                }

                const QImage& rgbaImg = rgbaRes.value();
                hasAlpha = Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(rgbaImg);

                const QString sheetPngRel = stemRelPath + QStringLiteral(".png");
                auto pngWriteRes = writePngFile(sheetPngRel, rgbaImg);
                if (pngWriteRes.isFailure()) {
                    m_result.errors.append(pngWriteRes.message());
                    m_result.failedCount += 1;
                    m_context.warning(pngWriteRes.message());
                    return Core::Result<void>::success();
                }

                auto mksRes = Domain::Material::VtexBuilder::buildSheetMks(
                    stemFileName + QStringLiteral(".png"),
                    rgbaImg.width(),
                    rgbaImg.height(),
                    *sheetRes.value());
                if (mksRes.isFailure()) {
                    m_result.errors.append(mksRes.message());
                    m_result.failedCount += 1;
                    m_context.warning(mksRes.message());
                    return Core::Result<void>::success();
                }

                const QString mksRelPath = stemRelPath + QStringLiteral(".mks");
                auto mksWriteRes = writeTextFile(mksRelPath, mksRes.value());
                if (mksWriteRes.isFailure()) {
                    m_result.errors.append(mksWriteRes.message());
                    m_result.failedCount += 1;
                    m_context.warning(mksWriteRes.message());
                    return Core::Result<void>::success();
                }

                vtexInputRelPath = mksRelPath;
                handledAsSheet = true;
            }
        }

        // Track B.2: Multi-frame VTF (frameCount > 1)
        if (!handledAsSheet && header.frameCount > 1) {
            QStringList frameFileNames;
            frameFileNames.reserve(header.frameCount);

            for (std::uint16_t f = 0; f < header.frameCount; ++f) {
                if (m_context.isCancelled()) {
                    return Core::Result<void>::cancelled(
                        QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
                }

                Domain::Material::VtfSliceSelector sel;
                sel.frame = f;
                auto frameRes = Domain::Material::VtfCodec::readSlice(vtfSpan, sel, baseVtf);
                if (frameRes.isFailure()) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to decode frame %1 of sprite VTF '%2': %3")
                        .arg(f).arg(baseVtf, frameRes.message());
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    return Core::Result<void>::success();
                }

                auto rgbaRes = Domain::Material::MaterialTextureSynthesizer::exportStraightRgba(
                    frameRes.value(), m_context.token());
                if (rgbaRes.isCancelled()) {
                    return Core::Result<void>::cancelled(rgbaRes.message());
                }
                if (rgbaRes.isFailure()) {
                    m_result.errors.append(rgbaRes.message());
                    m_result.failedCount += 1;
                    m_context.warning(rgbaRes.message());
                    return Core::Result<void>::success();
                }

                const QImage& rgbaImg = rgbaRes.value();
                if (!hasAlpha && Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(rgbaImg)) {
                    hasAlpha = true;
                }

                const QString frameSuffix = QStringLiteral("_%1.png").arg(f, 3, 10, QLatin1Char('0'));
                const QString frameRelPath = stemRelPath + frameSuffix;
                auto pngWriteRes = writePngFile(frameRelPath, rgbaImg);
                if (pngWriteRes.isFailure()) {
                    m_result.errors.append(pngWriteRes.message());
                    m_result.failedCount += 1;
                    m_context.warning(pngWriteRes.message());
                    return Core::Result<void>::success();
                }
                frameFileNames.append(stemFileName + frameSuffix);
            }

            auto mksRes = Domain::Material::VtexBuilder::buildMultiFrameMks(frameFileNames, true);
            if (mksRes.isFailure()) {
                m_result.errors.append(mksRes.message());
                m_result.failedCount += 1;
                m_context.warning(mksRes.message());
                return Core::Result<void>::success();
            }

            const QString mksRelPath = stemRelPath + QStringLiteral(".mks");
            auto mksWriteRes = writeTextFile(mksRelPath, mksRes.value());
            if (mksWriteRes.isFailure()) {
                m_result.errors.append(mksWriteRes.message());
                m_result.failedCount += 1;
                m_context.warning(mksWriteRes.message());
                return Core::Result<void>::success();
            }

            vtexInputRelPath = mksRelPath;
        } else if (!handledAsSheet) {
            // Track B.3: Single-frame sprite
            auto frame0Res = Domain::Material::VtfCodec::readSlice(vtfSpan, {}, baseVtf);
            if (frame0Res.isFailure()) {
                const QString err = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Failed to decode sprite VTF '%1': %2").arg(baseVtf, frame0Res.message());
                m_result.errors.append(err);
                m_result.failedCount += 1;
                m_context.warning(err);
                return Core::Result<void>::success();
            }

            auto rgbaRes = Domain::Material::MaterialTextureSynthesizer::exportStraightRgba(
                frame0Res.value(), m_context.token());
            if (rgbaRes.isCancelled()) {
                return Core::Result<void>::cancelled(rgbaRes.message());
            }
            if (rgbaRes.isFailure()) {
                m_result.errors.append(rgbaRes.message());
                m_result.failedCount += 1;
                m_context.warning(rgbaRes.message());
                return Core::Result<void>::success();
            }

            const QImage& rgbaImg = rgbaRes.value();
            hasAlpha = Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(rgbaImg);

            const QString pngRelPath = stemRelPath + QStringLiteral(".png");
            auto pngWriteRes = writePngFile(pngRelPath, rgbaImg);
            if (pngWriteRes.isFailure()) {
                m_result.errors.append(pngWriteRes.message());
                m_result.failedCount += 1;
                m_context.warning(pngWriteRes.message());
                return Core::Result<void>::success();
            }

            vtexInputRelPath = pngRelPath;
        }

        Domain::Material::VtexBuildRequest vtexReq;
        vtexReq.preset = hasAlpha
            ? Domain::Material::VtexPreset::Sprite2DAlpha
            : Domain::Material::VtexPreset::Sprite2DOpaque;
        vtexReq.inputRelativePath = vtexInputRelPath;
        vtexReq.sourceVtfHeader = header;

        auto vtexRes = Domain::Material::VtexBuilder::buildVtex(vtexReq);
        if (vtexRes.isFailure()) {
            m_result.errors.append(vtexRes.message());
            m_result.failedCount += 1;
            m_context.warning(vtexRes.message());
            return Core::Result<void>::success();
        }

        auto vtexWriteRes = writeTextFile(vtexRelPath, vtexRes.value());
        if (vtexWriteRes.isFailure()) {
            m_result.errors.append(vtexWriteRes.message());
            m_result.failedCount += 1;
            m_context.warning(vtexWriteRes.message());
            return Core::Result<void>::success();
        }

        addCompilableFile(vtexWriteRes.value());
        m_result.convertedSprites += 1;
        return Core::Result<void>::success();
    }

    Core::Result<void> processRegularMaterial(const QString& rawVmtPath)
    {
        if (m_context.isCancelled()) {
            return Core::Result<void>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        const QString vmtRelPath = normalizeMaterialRelativePath(rawVmtPath);
        if (vmtRelPath.isEmpty()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Empty material relative path specified");
            m_result.errors.append(err);
            m_result.failedCount += 1;
            return Core::Result<void>::success();
        }

        auto loadedRes = locateAndReadAsset(vmtRelPath, /*checkCs2Native=*/true);
        if (loadedRes.isCancelled()) {
            return Core::Result<void>::cancelled(loadedRes.message());
        }
        if (loadedRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to read material '%1': %2").arg(vmtRelPath, loadedRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        if (loadedRes.value().kind == Domain::Asset::AssetMatchKind::NativeCs2) {
            m_context.info(QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping '%1': already shipped natively in CS2").arg(vmtRelPath));
            m_result.skippedNative += 1;
            return Core::Result<void>::success();
        }
        if (loadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Material VMT not found: %1").arg(vmtRelPath);
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        auto parseRes = parseVmtWithPatch(loadedRes.value().bytes, vmtRelPath);
        if (parseRes.isCancelled()) {
            return Core::Result<void>::cancelled(parseRes.message());
        }
        if (parseRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to parse VMT '%1': %2").arg(vmtRelPath, parseRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        Domain::Material::VmtMaterial effectiveVmt = std::move(parseRes.value());
        emitMaterialWarnings(vmtRelPath, effectiveVmt.warnings);

        // Expand Subrect ($material + $pos/$size crop)
        std::optional<SubrectCrop> subrectCrop;
        if (effectiveVmt.normalizedShaderName == QStringLiteral("subrect")) {
            QSet<QString> visited;
            visited.insert(vmtRelPath);

            int depth = 0;
            constexpr int kMaxSubrectDepth = 4;
            while (effectiveVmt.normalizedShaderName == QStringLiteral("subrect") && depth < kMaxSubrectDepth) {
                ++depth;
                const auto posOpt = effectiveVmt.vec2Param(QStringLiteral("$pos"));
                const auto sizeOpt = effectiveVmt.vec2Param(QStringLiteral("$size"));
                if (!subrectCrop.has_value() && sizeOpt.has_value()) {
                    SubrectCrop c;
                    c.x = posOpt.has_value() ? static_cast<int>(std::lround((*posOpt)[0])) : 0;
                    c.y = posOpt.has_value() ? static_cast<int>(std::lround((*posOpt)[1])) : 0;
                    c.width = static_cast<int>(std::lround((*sizeOpt)[0]));
                    c.height = static_cast<int>(std::lround((*sizeOpt)[1]));
                    if (c.isValid()) {
                        subrectCrop = c;
                    }
                }

                const QString parentRaw = effectiveVmt.stringParam(QStringLiteral("$material"));
                const QString parentVmtRel = normalizeMaterialRelativePath(parentRaw);
                if (parentVmtRel.isEmpty() || visited.contains(parentVmtRel)) {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Subrect '%1' has invalid or cyclic $material reference: %2")
                        .arg(vmtRelPath, parentRaw);
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                    m_result.skippedUnsupported += 1;
                    return Core::Result<void>::success();
                }
                visited.insert(parentVmtRel);

                auto parentLoadedRes = locateAndReadAsset(parentVmtRel, /*checkCs2Native=*/false);
                if (parentLoadedRes.isCancelled()) {
                    return Core::Result<void>::cancelled(parentLoadedRes.message());
                }
                if (parentLoadedRes.isFailure()
                    || parentLoadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Subrect '%1' parent material not found: %2")
                        .arg(vmtRelPath, parentVmtRel);
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    return Core::Result<void>::success();
                }

                auto parentParseRes = parseVmtWithPatch(parentLoadedRes.value().bytes, parentVmtRel);
                if (parentParseRes.isCancelled()) {
                    return Core::Result<void>::cancelled(parentParseRes.message());
                }
                if (parentParseRes.isFailure()) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to parse parent VMT '%1' for subrect '%2': %3")
                        .arg(parentVmtRel, vmtRelPath, parentParseRes.message());
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    return Core::Result<void>::success();
                }

                effectiveVmt = std::move(parentParseRes.value());
                effectiveVmt.relativePath = vmtRelPath;
                emitMaterialWarnings(vmtRelPath, effectiveVmt.warnings);
            }
        }

        // Regular-materials-only filter (e.g., Material Tab): reject Skybox/Sprite/SpriteCard after Patch/Subrect expansion
        if (m_options.regularMaterialsOnly) {
            const QString& shader = effectiveVmt.normalizedShaderName;
            if (vmtRelPath.startsWith(QStringLiteral("materials/skybox/"))
                || shader == QStringLiteral("sky")
                || shader == QStringLiteral("sprite")
                || shader == QStringLiteral("spritecard")) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Skipping '%1': Skybox, Sprite, and SpriteCard materials are not supported in regular material conversion")
                    .arg(vmtRelPath);
                m_result.warnings.append(warn);
                m_result.skippedUnsupported += 1;
                m_context.warning(warn);
                return Core::Result<void>::success();
            }
        }

        // Probe referenced VTF headers and alpha metadata
        QHash<QString, Domain::Material::VtfProbeInfo> vtfProbes;
        const QString baseVtf = effectiveVmt.normalizedTexturePath(QStringLiteral("$basetexture"));
        if (!baseVtf.isEmpty()) {
            auto probeRes = probeVtf(baseVtf, subrectCrop, vtfProbes);
            if (probeRes.isCancelled()) {
                return Core::Result<void>::cancelled(probeRes.message());
            }
        }
        const QStringList extraBaseKeys = {
            QStringLiteral("$basetexture2"),
            QStringLiteral("$basetexture3"),
            QStringLiteral("$basetexture4")
        };
        for (const QString& key : extraBaseKeys) {
            const QString texPath = effectiveVmt.normalizedTexturePath(key);
            if (!texPath.isEmpty()) {
                auto probeRes = probeVtf(texPath, std::nullopt, vtfProbes);
                if (probeRes.isCancelled()) {
                    return Core::Result<void>::cancelled(probeRes.message());
                }
            }
        }

        // Plan translation
        Domain::Material::MaterialTranslatePolicy effectivePolicy = m_options.translatePolicy;
        if (m_options.forceSecondaryUvMaterials.contains(vmtRelPath)) {
            effectivePolicy.forceSecondaryUv = true;
        }
        const Domain::Material::MaterialPlan plan = Domain::Material::MaterialTranslator::plan(
            effectiveVmt,
            vtfProbes,
            effectivePolicy,
            m_options.defaultMaterialUsage);

        emitMaterialWarnings(vmtRelPath, plan.warnings);

        if (plan.targetShader == Domain::Material::TargetShader::Skip) {
            if (plan.warnings.isEmpty()) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Skipping '%1': material cannot be translated to a CS2 shader").arg(vmtRelPath);
                m_result.warnings.append(warn);
                m_context.warning(warn);
            }
            m_result.skippedUnsupported += 1;
            return Core::Result<void>::success();
        }
        if (m_options.regularMaterialsOnly
            && (plan.targetShader == Domain::Material::TargetShader::ExplicitVtexOnly
                || plan.targetShader == Domain::Material::TargetShader::Sky)) {
            const QString warn = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping '%1': Skybox, Sprite, and SpriteCard materials are not supported in regular material conversion")
                .arg(vmtRelPath);
            m_result.warnings.append(warn);
            m_result.skippedUnsupported += 1;
            m_context.warning(warn);
            return Core::Result<void>::success();
        }
        if (plan.targetShader == Domain::Material::TargetShader::ExplicitVtexOnly) {
            return convertExplicitSpriteParsed(vmtRelPath, effectiveVmt);
        }

        // Synthesize and export all planned PNG textures (regular .vmat NEVER emits .mks)
        QHash<QString, QString> exportedPaths;
        std::optional<Domain::Material::TextureAtlasFrameInfo> atlasInfo;

        // Pre-scan for animated uniform grid atlas exports (color + optional alpha)
        QHash<QString, QString> atlasColorTargets;
        QHash<QString, QString> atlasAlphaTargets;
        for (const auto& item : plan.textureExports) {
            if (item.flavor == Domain::Material::TextureExportFlavor::AnimatedColorAtlas) {
                atlasColorTargets.insert(item.sourceVtfPath, item.targetRelativePngPath);
            } else if (item.flavor == Domain::Material::TextureExportFlavor::AnimatedAlphaAtlas) {
                atlasAlphaTargets.insert(item.sourceVtfPath, item.targetRelativePngPath);
            }
        }

        for (const auto& item : plan.textureExports) {
            if (m_context.isCancelled()) {
                return Core::Result<void>::cancelled(
                    QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
            }

            const std::optional<SubrectCrop> itemCrop =
                (subrectCrop.has_value() && item.sourceVtfPath == baseVtf) ? subrectCrop : std::nullopt;

            if (item.flavor == Domain::Material::TextureExportFlavor::AnimatedColorAtlas
                || item.flavor == Domain::Material::TextureExportFlavor::AnimatedAlphaAtlas) {
                const bool wantAlpha = atlasAlphaTargets.contains(item.sourceVtfPath);
                auto atlasRes = exportAnimatedAtlas(
                    item.sourceVtfPath,
                    atlasColorTargets.value(item.sourceVtfPath),
                    atlasAlphaTargets.value(item.sourceVtfPath),
                    wantAlpha,
                    itemCrop);
                if (atlasRes.isCancelled()) {
                    return Core::Result<void>::cancelled(atlasRes.message());
                }
                if (atlasRes.isFailure()) {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to export animated atlas '%1' (role '%2') for '%3': %4")
                        .arg(item.sourceVtfPath, item.role, vmtRelPath, atlasRes.message());
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                    continue;
                }

                const auto& cachedAtlas = atlasRes.value();
                if (!atlasInfo.has_value()) {
                    atlasInfo = cachedAtlas.frameInfo;
                }
                if (item.flavor == Domain::Material::TextureExportFlavor::AnimatedColorAtlas
                    && !cachedAtlas.colorAtlasRelPath.isEmpty()) {
                    exportedPaths.insert(item.role, cachedAtlas.colorAtlasRelPath);
                } else if (item.flavor == Domain::Material::TextureExportFlavor::AnimatedAlphaAtlas
                    && !cachedAtlas.alphaAtlasRelPath.isEmpty()) {
                    exportedPaths.insert(item.role, cachedAtlas.alphaAtlasRelPath);
                }
                continue;
            }

            auto exportRes = exportPlannedTexture(item, itemCrop);
            if (exportRes.isCancelled()) {
                return Core::Result<void>::cancelled(exportRes.message());
            }
            if (exportRes.isFailure()) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Failed to export texture '%1' (role '%2') for '%3': %4")
                    .arg(item.sourceVtfPath, item.role, vmtRelPath, exportRes.message());
                m_result.warnings.append(warn);
                m_context.warning(warn);
                continue;
            }
            exportedPaths.insert(item.role, exportRes.value());
        }

        // Build and write .vmat
        auto vmatRes = Domain::Material::MaterialTranslator::buildVmat(
            effectiveVmt, plan, exportedPaths, effectivePolicy, atlasInfo);
        if (vmatRes.isSkipped()) {
            const QString warn = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping '%1': %2").arg(vmtRelPath, vmatRes.message());
            m_result.warnings.append(warn);
            m_context.warning(warn);
            m_result.skippedUnsupported += 1;
            return Core::Result<void>::success();
        }
        if (vmatRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to build .vmat for '%1': %2").arg(vmtRelPath, vmatRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }
        emitMaterialWarnings(vmtRelPath, vmatRes.value().warnings, plan.warnings.size());

        const QString vmatRelPath = vmtToVmatRelativePath(vmtRelPath);
        auto writeRes = writeTextFile(vmatRelPath, vmatRes.value().vmatContent);
        if (writeRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to write .vmat '%1': %2").arg(vmatRelPath, writeRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        addCompilableFile(writeRes.value());
        m_result.convertedMaterials += 1;
        return Core::Result<void>::success();
    }

    std::optional<Core::Path::FilesystemPath> locateReusedTextureFile(
        const QString& normalizedRelTexPath,
        const LegacyVmatInput& input) const
    {
        if (normalizedRelTexPath.isEmpty()) {
            return std::nullopt;
        }

        if (const auto destCandidate = m_options.destContentDir.resolveBelow(normalizedRelTexPath);
            destCandidate.has_value() && destCandidate->exists() && destCandidate->isFile()) {
            return *destCandidate;
        }

        for (const auto& root : input.textureRoots) {
            if (root.isEmpty()) {
                continue;
            }
            const auto candidate = root.resolveBelow(normalizedRelTexPath);
            if (candidate.has_value() && candidate->exists() && candidate->isFile()) {
                return *candidate;
            }
        }

        if (normalizedRelTexPath.startsWith(QStringLiteral("materials/"))
            && !input.virtualMaterialRoots.empty()) {
            const QString subRel = normalizedRelTexPath.mid(10);
            if (!subRel.isEmpty()) {
                for (const auto& vRoot : input.virtualMaterialRoots) {
                    if (vRoot.isEmpty()) {
                        continue;
                    }
                    const auto candidate = vRoot.resolveBelow(subRel);
                    if (candidate.has_value() && candidate->exists() && candidate->isFile()) {
                        return *candidate;
                    }
                }
            }
        }

        return std::nullopt;
    }

    Core::Result<QString> ensureReusedTextureInDest(
        const QString& normalizedRelTexPath,
        const Core::Path::FilesystemPath& srcAbsPath)
    {
        if (m_context.isCancelled()) {
            return Core::Result<QString>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        auto destRes = resolveDestPath(normalizedRelTexPath);
        if (destRes.isFailure()) {
            return Core::Result<QString>::failure(destRes.error(), destRes.message());
        }
        const Core::Path::FilesystemPath destPath = destRes.value();

        // In-place conversion or destination file already present: reuse directly without overwriting.
        if (destPath.exists()) {
            return Core::Result<QString>::success(normalizedRelTexPath);
        }

        const QString copyKey = destPath.toString().toLower();
        if (m_copiedTexturePaths.contains(copyKey)) {
            return Core::Result<QString>::success(normalizedRelTexPath);
        }

        Core::Error::ExecutionContext copyCtx{
            .stage = QStringLiteral("Copying reused material texture"),
            .resourcePath = srcAbsPath.toString(),
            .targetPath = destPath.toString()
        };
        auto copyRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<void> {
            Core::FileSystem::FileSystem::createDirectory(destPath.parentPath().toString());
            Core::FileSystem::FileSystem::copy(
                srcAbsPath.toString(),
                destPath.toString(),
                /*overwrite=*/false,
                m_context.token(),
                m_options.destContentDir);
            return Core::Result<void>::success();
        }, copyCtx);
        if (copyRes.isCancelled()) {
            return Core::Result<QString>::cancelled(copyRes.message());
        }
        if (copyRes.isFailure()) {
            return Core::Result<QString>::failure(copyRes.error(), copyRes.message());
        }

        m_copiedTexturePaths.insert(copyKey);
        recordGeneratedFile(destPath.toString(), /*isNewlyCreated=*/true);
        return Core::Result<QString>::success(normalizedRelTexPath);
    }

    Core::Result<CachedAtlasExport> exportMksAnimatedAtlas(
        const QString& normalizedMksRelPath,
        const Core::Path::FilesystemPath& mksAbsPath,
        bool wantAlphaAtlas)
    {
        if (m_context.isCancelled()) {
            return Core::Result<CachedAtlasExport>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        const QString cacheKey = QStringLiteral("mks:%1").arg(mksAbsPath.toString().toLower());
        const auto cachedIt = m_exportedAtlasCache.constFind(cacheKey);
        if (cachedIt != m_exportedAtlasCache.constEnd()
            && (!wantAlphaAtlas || cachedIt.value().alphaChecked)) {
            return Core::Result<CachedAtlasExport>::success(cachedIt.value());
        }

        Core::Error::ExecutionContext readCtx{
            .stage = QStringLiteral("Reading MKS sequence file"),
            .resourcePath = mksAbsPath.toString()
        };
        auto mksBytesRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<QByteArray> {
            return Core::Result<QByteArray>::success(
                Core::FileSystem::FileSystem::readAll(mksAbsPath.toString()));
        }, readCtx);
        if (mksBytesRes.isCancelled()) {
            return Core::Result<CachedAtlasExport>::cancelled(mksBytesRes.message());
        }
        if (mksBytesRes.isFailure()) {
            return Core::Result<CachedAtlasExport>::failure(mksBytesRes.error(), mksBytesRes.message());
        }

        const QStringList frameNames = parseMksFrameFileNames(mksBytesRes.value());
        if (frameNames.isEmpty()) {
            return Core::Result<CachedAtlasExport>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("MaterialConvertWorkflow", "MKS sequence file contains no frames: %1")
                    .arg(normalizedMksRelPath));
        }

        const Core::Path::FilesystemPath mksDir = mksAbsPath.parentPath();
        QVector<QImage> frames;
        frames.reserve(frameNames.size());
        for (const QString& frameName : frameNames) {
            if (m_context.isCancelled()) {
                return Core::Result<CachedAtlasExport>::cancelled(
                    QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
            }
            const auto framePathOpt = mksDir.resolveBelow(frameName);
            if (!framePathOpt.has_value() || !framePathOpt->exists()) {
                return Core::Result<CachedAtlasExport>::failure(
                    Core::Error::ErrorCode::FileNotFound,
                    QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "MKS sequence frame '%1' not found for '%2'")
                        .arg(frameName, normalizedMksRelPath));
            }
            auto imgRes = Domain::Material::TextureIO::readImage(*framePathOpt);
            if (imgRes.isFailure()) {
                return Core::Result<CachedAtlasExport>::failure(imgRes.error(), imgRes.message());
            }
            frames.push_back(std::move(imgRes.value()));
        }

        auto atlasRes = Domain::Material::MaterialTextureSynthesizer::synthesizeUniformGridAtlas(
            frames, wantAlphaAtlas, m_context.token());
        if (atlasRes.isCancelled()) {
            return Core::Result<CachedAtlasExport>::cancelled(atlasRes.message());
        }
        if (atlasRes.isFailure()) {
            return Core::Result<CachedAtlasExport>::failure(atlasRes.error(), atlasRes.message());
        }

        const auto& atlas = atlasRes.value();
        QString colorRelPng = makeSuffixedPngPath(normalizedMksRelPath, QStringLiteral("_atlas"));
        const QString alphaRelPng = makeSuffixedPngPath(normalizedMksRelPath, QStringLiteral("_atlas_trans"));

        const bool colorAlreadyWritten = (cachedIt != m_exportedAtlasCache.constEnd()
            && !cachedIt.value().colorAtlasRelPath.isEmpty());
        if (!colorAlreadyWritten) {
            auto colorWriteRes = writePngFile(colorRelPng, atlas.colorAtlas);
            if (colorWriteRes.isFailure()) {
                return Core::Result<CachedAtlasExport>::failure(colorWriteRes.error(), colorWriteRes.message());
            }
        } else {
            colorRelPng = cachedIt.value().colorAtlasRelPath;
        }

        QString writtenAlphaRelPng;
        if (wantAlphaAtlas && atlas.alphaAtlas.has_value()) {
            auto alphaWriteRes = writePngFile(alphaRelPng, *atlas.alphaAtlas);
            if (alphaWriteRes.isFailure()) {
                return Core::Result<CachedAtlasExport>::failure(alphaWriteRes.error(), alphaWriteRes.message());
            }
            writtenAlphaRelPng = alphaRelPng;
        }

        CachedAtlasExport entry;
        entry.colorAtlasRelPath = colorRelPng;
        entry.alphaAtlasRelPath = writtenAlphaRelPng;
        entry.frameInfo = Domain::Material::TextureAtlasFrameInfo{
            atlas.cols,
            atlas.rows,
            atlas.cellCount
        };
        entry.alphaChecked = wantAlphaAtlas;

        m_exportedAtlasCache.insert(cacheKey, entry);
        return Core::Result<CachedAtlasExport>::success(std::move(entry));
    }

    Core::Result<void> resolveLegacyVmatLayerRoughnessAndMetalness(
        const QString& vmatRelPath,
        const Domain::Material::VmtMaterial& vmt,
        const QHash<QString, QString>& layer0Textures,
        const LegacyVmatInput& input,
        int layerIndex,
        const QString& roughnessRole,
        const QString& metalnessRole,
        bool allowMetalness,
        std::initializer_list<const char*> roughKeys,
        std::initializer_list<const char*> metalKeys,
        QHash<QString, QString>& exportedPaths)
    {
        const QString surfaceProp = vmtLayerSurfaceProp(vmt, layerIndex);
        const bool isMetallic = Domain::Material::MaterialTextureSynthesizer::isMetallicSurfaceProp(surfaceProp);
        const bool hasPhongExpTex = vmtLayerHasPhongExponentTexture(vmt, layerIndex);
        const bool hasSpecMask = vmtLayerHasSpecMask(vmt, layerIndex);
        const bool hasEnvmapTint = vmt.hasParam(QStringLiteral("$envmaptint"));

        // Pure diffuse or maskless $phong: omit from exportedPaths so MaterialTranslator writes
        // the calibrated $phongexponent or $surfaceprop physical baseline constant vector.
        if (!hasPhongExpTex && !hasSpecMask) {
            return Core::Result<void>::success();
        }

        const QString rawRoughVal = firstLayer0TextureValue(layer0Textures, roughKeys);
        std::optional<Core::Path::FilesystemPath> srcRoughFile;
        QString normRoughRel;
        if (!rawRoughVal.isEmpty() && !isConstantVectorValue(rawRoughVal)) {
            normRoughRel = normalizeReusedTextureRelPath(rawRoughVal);
            if (!normRoughRel.isEmpty() && !isCs2DefaultTexturePath(normRoughRel)) {
                srcRoughFile = locateReusedTextureFile(normRoughRel, input);
                if (!srcRoughFile.has_value()) {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Roughness texture '%1' not found for '%2'; falling back to physical baseline constant")
                        .arg(normRoughRel, vmatRelPath);
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                }
            }
        }

        const bool needsGlossyRemap = !hasPhongExpTex && hasSpecMask && !hasEnvmapTint;
        QImage cachedRoughImg;

        if (srcRoughFile.has_value()) {
            if (needsGlossyRemap) {
                const QString remapKey = QStringLiteral("%1|%2")
                    .arg(srcRoughFile->toString().toLower())
                    .arg(isMetallic ? 1 : 0);
                const auto cachedIt = m_remappedRoughnessCache.constFind(remapKey);
                if (cachedIt != m_remappedRoughnessCache.constEnd()) {
                    exportedPaths.insert(roughnessRole, cachedIt.value());
                } else {
                    auto imgRes = Domain::Material::TextureIO::readImage(*srcRoughFile);
                    if (imgRes.isFailure()) {
                        const QString warn = QCoreApplication::translate(
                            "MaterialConvertWorkflow",
                            "Failed to read roughness texture '%1' for '%2' (%3); falling back to physical baseline constant")
                            .arg(normRoughRel, vmatRelPath, imgRes.message());
                        m_result.warnings.append(warn);
                        m_context.warning(warn);
                    } else {
                        cachedRoughImg = std::move(imgRes.value());
                        auto remapRes = Domain::Material::MaterialTextureSynthesizer::remapSource1ImportRoughness(
                            cachedRoughImg, isMetallic, m_context.token());
                        if (remapRes.isCancelled()) {
                            return Core::Result<void>::cancelled(remapRes.message());
                        }
                        if (remapRes.isFailure()) {
                            const QString warn = QCoreApplication::translate(
                                "MaterialConvertWorkflow",
                                "Failed to remap roughness texture '%1' for '%2': %3")
                                .arg(normRoughRel, vmatRelPath, remapRes.message());
                            m_result.warnings.append(warn);
                            m_context.warning(warn);
                        } else {
                            QString targetRelPng = replaceExtensionWithPng(normRoughRel, QStringLiteral("_calibrated"));
                            const auto existingKeyIt = m_writtenPngKeyByPath.constFind(targetRelPng);
                            if (existingKeyIt != m_writtenPngKeyByPath.constEnd() && existingKeyIt.value() != remapKey) {
                                const QByteArray digest = QCryptographicHash::hash(remapKey.toUtf8(), QCryptographicHash::Sha1).toHex();
                                targetRelPng = insertSuffixBeforeExtension(
                                    targetRelPng, QStringLiteral("_") + QString::fromLatin1(digest.left(8)));
                            }
                            auto writeRes = writePngFile(targetRelPng, remapRes.value());
                            if (writeRes.isFailure()) {
                                const QString warn = QCoreApplication::translate(
                                    "MaterialConvertWorkflow",
                                    "Failed to write remapped roughness texture '%1' for '%2': %3")
                                    .arg(targetRelPng, vmatRelPath, writeRes.message());
                                m_result.warnings.append(warn);
                                m_context.warning(warn);
                            } else {
                                m_remappedRoughnessCache.insert(remapKey, targetRelPng);
                                m_writtenPngKeyByPath.insert(targetRelPng, remapKey);
                                exportedPaths.insert(roughnessRole, targetRelPng);
                            }
                        }
                    }
                }
            } else {
                auto reuseRes = ensureReusedTextureInDest(normRoughRel, *srcRoughFile);
                if (reuseRes.isCancelled()) {
                    return Core::Result<void>::cancelled(reuseRes.message());
                }
                if (reuseRes.isFailure()) {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to reuse roughness texture '%1' for '%2': %3")
                        .arg(normRoughRel, vmatRelPath, reuseRes.message());
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                } else {
                    exportedPaths.insert(roughnessRole, reuseRes.value());
                }
            }
        }

        // Metalness (only for metallic $surfaceprop)
        if (allowMetalness && isMetallic && !metalnessRole.isEmpty()) {
            bool metalPopulated = false;
            const QString rawMetalVal = firstLayer0TextureValue(layer0Textures, metalKeys);
            if (!rawMetalVal.isEmpty() && !isConstantVectorValue(rawMetalVal)) {
                const QString normMetalRel = normalizeReusedTextureRelPath(rawMetalVal);
                if (!normMetalRel.isEmpty() && !isCs2DefaultTexturePath(normMetalRel)) {
                    if (const auto srcMetal = locateReusedTextureFile(normMetalRel, input); srcMetal.has_value()) {
                        auto reuseRes = ensureReusedTextureInDest(normMetalRel, *srcMetal);
                        if (reuseRes.isCancelled()) {
                            return Core::Result<void>::cancelled(reuseRes.message());
                        }
                        if (reuseRes.isSuccess()) {
                            exportedPaths.insert(metalnessRole, reuseRes.value());
                            metalPopulated = true;
                        }
                    }
                }
            }

            if (!metalPopulated && hasSpecMask && !hasPhongExpTex && srcRoughFile.has_value()) {
                const QString metalCacheKey = QStringLiteral("metal:%1|%2")
                    .arg(srcRoughFile->toString().toLower())
                    .arg(hasEnvmapTint ? 1 : 0);
                const auto cachedMetalIt = m_remappedRoughnessCache.constFind(metalCacheKey);
                if (cachedMetalIt != m_remappedRoughnessCache.constEnd()) {
                    exportedPaths.insert(metalnessRole, cachedMetalIt.value());
                } else {
                    if (cachedRoughImg.isNull()) {
                        auto imgRes = Domain::Material::TextureIO::readImage(*srcRoughFile);
                        if (imgRes.isSuccess()) {
                            cachedRoughImg = std::move(imgRes.value());
                        }
                    }
                    if (!cachedRoughImg.isNull()) {
                        auto metalRes = Domain::Material::MaterialTextureSynthesizer::synthesizeMetalnessFromSource1ImportRoughness(
                            cachedRoughImg, hasEnvmapTint, m_context.token());
                        if (metalRes.isCancelled()) {
                            return Core::Result<void>::cancelled(metalRes.message());
                        }
                        if (metalRes.isSuccess()) {
                            QString metalRelPng = makeSuffixedPngPath(normRoughRel, QStringLiteral("_metal"));
                            const auto existingKeyIt = m_writtenPngKeyByPath.constFind(metalRelPng);
                            if (existingKeyIt != m_writtenPngKeyByPath.constEnd() && existingKeyIt.value() != metalCacheKey) {
                                const QByteArray digest = QCryptographicHash::hash(metalCacheKey.toUtf8(), QCryptographicHash::Sha1).toHex();
                                metalRelPng = insertSuffixBeforeExtension(
                                    metalRelPng, QStringLiteral("_") + QString::fromLatin1(digest.left(8)));
                            }
                            auto writeRes = writePngFile(metalRelPng, metalRes.value());
                            if (writeRes.isSuccess()) {
                                m_remappedRoughnessCache.insert(metalCacheKey, metalRelPng);
                                m_writtenPngKeyByPath.insert(metalRelPng, metalCacheKey);
                                exportedPaths.insert(metalnessRole, metalRelPng);
                            }
                        }
                    }
                }
            }
        }

        return Core::Result<void>::success();
    }

    Core::Result<void> processLegacyVmat(const LegacyVmatInput& input)
    {
        if (m_context.isCancelled()) {
            return Core::Result<void>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        const QString vmatRelPath = normalizeVmatRelativePath(input.canonicalVmatRelPath);
        if (vmatRelPath.isEmpty()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Empty VMAT relative path specified");
            m_result.errors.append(err);
            m_result.failedCount += 1;
            return Core::Result<void>::success();
        }

        if (!m_options.overwriteNativeAssets && m_options.cs2Index
            && m_options.cs2Index->hasCs2NativeAsset(vmatRelPath)) {
            m_context.info(QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping '%1': already shipped natively in CS2").arg(vmatRelPath));
            m_result.skippedNative += 1;
            return Core::Result<void>::success();
        }

        if (input.sourceVmatFile.isEmpty() || !input.sourceVmatFile.exists()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Source VMAT file not found: %1").arg(input.sourceVmatFile.toString());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        Core::Error::ExecutionContext readCtx{
            .stage = QStringLiteral("Reading legacy VMAT"),
            .resourcePath = input.sourceVmatFile.toString()
        };
        auto bytesRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<QByteArray> {
            return Core::Result<QByteArray>::success(
                Core::FileSystem::FileSystem::readAll(input.sourceVmatFile.toString()));
        }, readCtx);
        if (bytesRes.isCancelled()) {
            return Core::Result<void>::cancelled(bytesRes.message());
        }
        if (bytesRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to read VMAT '%1': %2").arg(vmatRelPath, bytesRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        const QByteArray& vmatBytes = bytesRes.value();
        const Domain::Material::VmatLegacyInspectResult inspect =
            Domain::Material::VmtParser::inspectLegacyVmat(vmatBytes);
        if (!inspect.hasLegacyImport) {
            const QString warn = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping '%1': VMAT does not contain a valid legacy_import block").arg(vmatRelPath);
            m_result.warnings.append(warn);
            m_result.skippedUnsupported += 1;
            m_context.warning(warn);
            return Core::Result<void>::success();
        }

        const QString logicalVmtRelPath = vmatToLogicalVmtRelativePath(vmatRelPath);
        auto parseRes = Domain::Material::VmtParser::parseLegacyVmat(
            vmatBytes,
            logicalVmtRelPath,
            [this](const QString& normalizedIncludePath) {
                return resolvePatchInclude(normalizedIncludePath);
            });
        if (parseRes.isCancelled()) {
            return Core::Result<void>::cancelled(parseRes.message());
        }
        if (parseRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to parse legacy VMAT '%1': %2").arg(vmatRelPath, parseRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        Domain::Material::VmatLegacyDocument legacyDoc = std::move(parseRes.value());
        Domain::Material::VmtMaterial effectiveVmt = std::move(legacyDoc.vmt);
        emitMaterialWarnings(vmatRelPath, effectiveVmt.warnings);

        // Expand Subrect using standard VMT parent lookup if present in legacy_import.
        if (effectiveVmt.normalizedShaderName == QStringLiteral("subrect")) {
            QSet<QString> visited;
            visited.insert(logicalVmtRelPath);

            int depth = 0;
            constexpr int kMaxSubrectDepth = 4;
            while (effectiveVmt.normalizedShaderName == QStringLiteral("subrect") && depth < kMaxSubrectDepth) {
                ++depth;
                const QString parentRaw = effectiveVmt.stringParam(QStringLiteral("$material"));
                const QString parentVmtRel = normalizeMaterialRelativePath(parentRaw);
                if (parentVmtRel.isEmpty() || visited.contains(parentVmtRel)) {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Subrect '%1' has invalid or cyclic $material reference: %2")
                        .arg(vmatRelPath, parentRaw);
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                    m_result.skippedUnsupported += 1;
                    return Core::Result<void>::success();
                }
                visited.insert(parentVmtRel);

                auto parentLoadedRes = locateAndReadAsset(parentVmtRel, /*checkCs2Native=*/false);
                if (parentLoadedRes.isCancelled()) {
                    return Core::Result<void>::cancelled(parentLoadedRes.message());
                }
                if (parentLoadedRes.isFailure()
                    || parentLoadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Subrect '%1' parent material not found: %2")
                        .arg(vmatRelPath, parentVmtRel);
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    return Core::Result<void>::success();
                }

                auto parentParseRes = parseVmtWithPatch(parentLoadedRes.value().bytes, parentVmtRel);
                if (parentParseRes.isCancelled()) {
                    return Core::Result<void>::cancelled(parentParseRes.message());
                }
                if (parentParseRes.isFailure()) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to parse parent VMT '%1' for subrect '%2': %3")
                        .arg(parentVmtRel, vmatRelPath, parentParseRes.message());
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    return Core::Result<void>::success();
                }

                effectiveVmt = std::move(parentParseRes.value());
                effectiveVmt.relativePath = logicalVmtRelPath;
                emitMaterialWarnings(vmatRelPath, effectiveVmt.warnings);
            }
        }

        if (m_options.regularMaterialsOnly) {
            const QString& shader = effectiveVmt.normalizedShaderName;
            if (vmatRelPath.startsWith(QStringLiteral("materials/skybox/"))
                || shader == QStringLiteral("sky")
                || shader == QStringLiteral("sprite")
                || shader == QStringLiteral("spritecard")) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Skipping '%1': Skybox, Sprite, and SpriteCard materials are not supported in regular material conversion")
                    .arg(vmatRelPath);
                m_result.warnings.append(warn);
                m_result.skippedUnsupported += 1;
                m_context.warning(warn);
                return Core::Result<void>::success();
            }
        }

        // Probe reused Layer0 textures for alpha / MKS frame metadata before planning.
        const QHash<QString, QString>& layer0Tex = legacyDoc.layer0Textures;
        const QString baseVtfKey = effectiveVmt.normalizedTexturePath(QStringLiteral("$basetexture"));
        QHash<QString, Domain::Material::VtfProbeInfo> vtfProbes;

        const QString rawPrimaryColorVal = firstLayer0TextureValue(
            layer0Tex, {"texturelayer1color", "texturecolor1", "texturecolor", "glasstintcolor"});
        const QString rawTransVal = firstLayer0TextureValue(
            layer0Tex, {"texturetranslucency", "texturelayer1translucency", "texturetranslucency1", "glassmasktranslucency"});

        bool hasExplicitTransTex = false;
        if (!rawTransVal.isEmpty()) {
            if (isConstantVectorValue(rawTransVal)) {
                hasExplicitTransTex = true;
            } else {
                const QString normTrans = normalizeReusedTextureRelPath(rawTransVal);
                if (isCs2DefaultTexturePath(normTrans) || locateReusedTextureFile(normTrans, input).has_value()) {
                    hasExplicitTransTex = true;
                }
            }
        }

        QImage cachedPrimaryColorImg;
        bool probedAlpha = hasExplicitTransTex;
        std::uint16_t probedMksFrames = 1;

        if (!rawPrimaryColorVal.isEmpty() && !isConstantVectorValue(rawPrimaryColorVal)) {
            const QString normPrimary = normalizeReusedTextureRelPath(rawPrimaryColorVal);
            if (!normPrimary.isEmpty() && !isCs2DefaultTexturePath(normPrimary)) {
                if (const auto srcPrimary = locateReusedTextureFile(normPrimary, input); srcPrimary.has_value()) {
                    if (normPrimary.endsWith(QStringLiteral(".mks"))) {
                        Core::Error::ExecutionContext mksCtx{
                            .stage = QStringLiteral("Probing MKS sequence file"),
                            .resourcePath = srcPrimary->toString()
                        };
                        auto mksProbeRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<QByteArray> {
                            return Core::Result<QByteArray>::success(
                                Core::FileSystem::FileSystem::readAll(srcPrimary->toString()));
                        }, mksCtx);
                        if (mksProbeRes.isSuccess()) {
                            const QStringList frameNames = parseMksFrameFileNames(mksProbeRes.value());
                            if (!frameNames.isEmpty()) {
                                probedMksFrames = static_cast<std::uint16_t>(
                                    std::min<qsizetype>(frameNames.size(), 65535));
                            }
                        }
                    } else if (!probedAlpha) {
                        const bool mightUseAlpha = effectiveVmt.boolParam(QStringLiteral("$alphatest"))
                            || effectiveVmt.boolParam(QStringLiteral("$translucent"))
                            || effectiveVmt.boolParam(QStringLiteral("$decal"))
                            || effectiveVmt.boolParam(QStringLiteral("$blendtintbybasealpha"))
                            || effectiveVmt.normalizedShaderName == QStringLiteral("shatteredglass")
                            || effectiveVmt.normalizedShaderName == QStringLiteral("sprite")
                            || effectiveVmt.normalizedShaderName == QStringLiteral("unlitgeneric");
                        if (mightUseAlpha) {
                            auto imgRes = Domain::Material::TextureIO::readImage(*srcPrimary);
                            if (imgRes.isSuccess()) {
                                cachedPrimaryColorImg = std::move(imgRes.value());
                                probedAlpha = Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(
                                    cachedPrimaryColorImg);
                            }
                        }
                    }
                }
            }
        }

        if (!baseVtfKey.isEmpty()) {
            Domain::Material::VtfProbeInfo probe;
            Domain::Material::VtfHeaderInfo hdr;
            hdr.frameCount = probedMksFrames;
            hdr.hasAlphaChannel = probedAlpha;
            probe.header = hdr;
            probe.hasNonOpaqueAlpha = probedAlpha;
            vtfProbes.insert(baseVtfKey, probe);
        }

        Domain::Material::MaterialTranslatePolicy effectivePolicy = m_options.translatePolicy;
        const QString vmtLookupKey = vmatRelPath.endsWith(QStringLiteral(".vmat"), Qt::CaseInsensitive)
            ? (vmatRelPath.left(vmatRelPath.size() - 5) + QStringLiteral(".vmt"))
            : vmatRelPath;
        if (m_options.forceSecondaryUvMaterials.contains(vmtLookupKey)
            || m_options.forceSecondaryUvMaterials.contains(vmatRelPath)) {
            effectivePolicy.forceSecondaryUv = true;
        }

        const Domain::Material::MaterialPlan plan = Domain::Material::MaterialTranslator::plan(
            effectiveVmt,
            vtfProbes,
            effectivePolicy,
            m_options.defaultMaterialUsage);

        emitMaterialWarnings(vmatRelPath, plan.warnings);

        if (plan.targetShader == Domain::Material::TargetShader::Skip) {
            if (plan.warnings.isEmpty()) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Skipping '%1': material cannot be translated to a CS2 shader").arg(vmatRelPath);
                m_result.warnings.append(warn);
                m_context.warning(warn);
            }
            m_result.skippedUnsupported += 1;
            return Core::Result<void>::success();
        }
        if (m_options.regularMaterialsOnly
            && (plan.targetShader == Domain::Material::TargetShader::ExplicitVtexOnly
                || plan.targetShader == Domain::Material::TargetShader::Sky)) {
            const QString warn = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping '%1': Skybox, Sprite, and SpriteCard materials are not supported in regular material conversion")
                .arg(vmatRelPath);
            m_result.warnings.append(warn);
            m_result.skippedUnsupported += 1;
            m_context.warning(warn);
            return Core::Result<void>::success();
        }

        QHash<QString, QString> exportedPaths;
        std::optional<Domain::Material::TextureAtlasFrameInfo> atlasInfo;
        bool primaryMissingFailed = false;

        auto reuseSlot = [&](
            const QString& role,
            std::initializer_list<const char*> candidateKeys,
            bool isRequiredPrimary,
            bool allowMksAtlas = false,
            bool wantMksAlpha = false,
            const QString& mksAlphaRole = {},
            bool skipDefaultTexture = false) -> Core::Result<bool>
        {
            const QString rawVal = firstLayer0TextureValue(layer0Tex, candidateKeys);
            if (rawVal.isEmpty()) {
                if (isRequiredPrimary) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Primary texture slot '%1' is missing in VMAT '%2' (source shader: %3)")
                        .arg(role, vmatRelPath, legacyDoc.sourceShader.isEmpty() ? QStringLiteral("unknown") : legacyDoc.sourceShader);
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    primaryMissingFailed = true;
                }
                return Core::Result<bool>::success(false);
            }

            if (isConstantVectorValue(rawVal)) {
                if (!skipDefaultTexture) {
                    exportedPaths.insert(role, rawVal);
                }
                return Core::Result<bool>::success(true);
            }

            const QString normRel = normalizeReusedTextureRelPath(rawVal);
            if (normRel.isEmpty()) {
                if (isRequiredPrimary) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Primary texture slot '%1' has an empty path in VMAT '%2'")
                        .arg(role, vmatRelPath);
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    primaryMissingFailed = true;
                }
                return Core::Result<bool>::success(false);
            }

            if (isCs2DefaultTexturePath(normRel)) {
                if (!skipDefaultTexture) {
                    exportedPaths.insert(role, normRel);
                }
                return Core::Result<bool>::success(true);
            }

            const auto srcFile = locateReusedTextureFile(normRel, input);
            if (!srcFile.has_value()) {
                if (isRequiredPrimary) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Primary texture '%1' (role '%2') referenced by VMAT '%3' was not found on disk")
                        .arg(normRel, role, vmatRelPath);
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    primaryMissingFailed = true;
                } else {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Auxiliary texture '%1' (role '%2') referenced by VMAT '%3' was not found; degrading gracefully")
                        .arg(normRel, role, vmatRelPath);
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                }
                return Core::Result<bool>::success(false);
            }

            if (allowMksAtlas && normRel.endsWith(QStringLiteral(".mks"))) {
                auto atlasRes = exportMksAnimatedAtlas(normRel, *srcFile, wantMksAlpha);
                if (atlasRes.isCancelled()) {
                    return Core::Result<bool>::cancelled(atlasRes.message());
                }
                if (atlasRes.isFailure()) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to build animated atlas from MKS '%1' for VMAT '%2': %3")
                        .arg(normRel, vmatRelPath, atlasRes.message());
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    primaryMissingFailed = true;
                    return Core::Result<bool>::success(false);
                }
                const auto& cachedAtlas = atlasRes.value();
                atlasInfo = cachedAtlas.frameInfo;
                exportedPaths.insert(role, cachedAtlas.colorAtlasRelPath);
                if (wantMksAlpha && !mksAlphaRole.isEmpty() && !cachedAtlas.alphaAtlasRelPath.isEmpty()) {
                    exportedPaths.insert(mksAlphaRole, cachedAtlas.alphaAtlasRelPath);
                }
                return Core::Result<bool>::success(true);
            }

            auto reuseRes = ensureReusedTextureInDest(normRel, *srcFile);
            if (reuseRes.isCancelled()) {
                return Core::Result<bool>::cancelled(reuseRes.message());
            }
            if (reuseRes.isFailure()) {
                if (isRequiredPrimary) {
                    const QString err = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to prepare primary texture '%1' for VMAT '%2': %3")
                        .arg(normRel, vmatRelPath, reuseRes.message());
                    m_result.errors.append(err);
                    m_result.failedCount += 1;
                    m_context.warning(err);
                    primaryMissingFailed = true;
                } else {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Failed to prepare auxiliary texture '%1' (role '%2') for VMAT '%3': %4")
                        .arg(normRel, role, vmatRelPath, reuseRes.message());
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                }
                return Core::Result<bool>::success(false);
            }

            exportedPaths.insert(role, reuseRes.value());
            return Core::Result<bool>::success(true);
        };

        auto ensureTranslucencySlot = [&](
            const QString& transRole,
            std::initializer_list<const char*> transKeys,
            bool expectedAlpha) -> Core::Result<void>
        {
            if (exportedPaths.contains(transRole)) {
                return Core::Result<void>::success();
            }
            auto transRes = reuseSlot(transRole, transKeys, /*isRequiredPrimary=*/false);
            if (transRes.isCancelled()) {
                return Core::Result<void>::cancelled(transRes.message());
            }
            if (transRes.value()) {
                return Core::Result<void>::success();
            }

            // Fallback: if the reused primary color image itself carries non-opaque alpha (e.g. 32-bit TGA),
            // extract it as a linear grayscale alpha mask PNG.
            if (expectedAlpha && !cachedPrimaryColorImg.isNull()
                && Domain::Material::MaterialTextureSynthesizer::hasNonOpaqueAlpha(cachedPrimaryColorImg)) {
                auto alphaRes = Domain::Material::MaterialTextureSynthesizer::extractAlphaMask(
                    cachedPrimaryColorImg, m_context.token());
                if (alphaRes.isCancelled()) {
                    return Core::Result<void>::cancelled(alphaRes.message());
                }
                if (alphaRes.isSuccess()) {
                    const QString normPrimary = normalizeReusedTextureRelPath(rawPrimaryColorVal);
                    const QString transPngRel = makeSuffixedPngPath(normPrimary, QStringLiteral("_trans"));
                    auto writeRes = writePngFile(transPngRel, alphaRes.value());
                    if (writeRes.isSuccess()) {
                        exportedPaths.insert(transRole, transPngRel);
                        return Core::Result<void>::success();
                    }
                }
            }

            if (expectedAlpha) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Translucency texture is missing for '%1'; continuing without separate alpha mask")
                    .arg(vmatRelPath);
                m_result.warnings.append(warn);
                m_context.warning(warn);
            }
            return Core::Result<void>::success();
        };

        using TS = Domain::Material::TargetShader;
        switch (plan.targetShader) {
        case TS::CsgoEnvironment: {
            auto cRes = reuseSlot(
                QStringLiteral("TextureColor1"),
                {"texturelayer1color", "texturecolor1", "texturecolor"},
                /*isRequiredPrimary=*/true);
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto nRes = reuseSlot(
                QStringLiteral("TextureNormal1"),
                {"texturelayer1normal", "texturenormal1", "texturenormal"},
                false);
            if (nRes.isCancelled()) return Core::Result<void>::cancelled(nRes.message());

            auto rRes = resolveLegacyVmatLayerRoughnessAndMetalness(
                vmatRelPath, effectiveVmt, layer0Tex, input, 1,
                QStringLiteral("TextureRoughness1"),
                QStringLiteral("TextureMetalness1"),
                true,
                {"texturelayer1roughness", "textureroughness1", "textureroughness"},
                {"texturemetalness1", "texturelayer1metalness", "texturemetalness"},
                exportedPaths);
            if (rRes.isCancelled()) return rRes;

            auto aoRes = reuseSlot(
                QStringLiteral("TextureAmbientOcclusion1"),
                {"texturelayer1ambientocclusion", "textureambientocclusion1", "textureambientocclusion"},
                false, false, false, {}, /*skipDefaultTexture=*/true);
            if (aoRes.isCancelled()) return Core::Result<void>::cancelled(aoRes.message());

            if (effectiveVmt.boolParam(QStringLiteral("$alphatest"))) {
                auto tRes = ensureTranslucencySlot(
                    QStringLiteral("TextureTranslucency1"),
                    {"texturelayer1translucency", "texturetranslucency1", "texturetranslucency"},
                    true);
                if (tRes.isCancelled()) return tRes;
            }
            if (effectiveVmt.boolParam(QStringLiteral("$blendtintbybasealpha"))) {
                auto tmRes = reuseSlot(
                    QStringLiteral("TextureTintMask1"),
                    {"texturetintmask1", "texturelayer1tintmask", "texturetintmask"},
                    false);
                if (tmRes.isCancelled()) return Core::Result<void>::cancelled(tmRes.message());
            }
            break;
        }

        case TS::CsgoEnvironmentBlend: {
            auto c1Res = reuseSlot(
                QStringLiteral("TextureColor1"),
                {"texturelayer1color", "texturecolor1", "texturecolor"},
                true);
            if (c1Res.isCancelled()) return Core::Result<void>::cancelled(c1Res.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            const bool hasBase2 = !effectiveVmt.normalizedTexturePath(QStringLiteral("$basetexture2")).isEmpty();
            auto c2Res = reuseSlot(
                QStringLiteral("TextureColor2"),
                {"texturelayer2color", "texturecolor2"},
                hasBase2);
            if (c2Res.isCancelled()) return Core::Result<void>::cancelled(c2Res.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto n1Res = reuseSlot(QStringLiteral("TextureNormal1"), {"texturelayer1normal", "texturenormal1", "texturenormal"}, false);
            if (n1Res.isCancelled()) return Core::Result<void>::cancelled(n1Res.message());
            auto n2Res = reuseSlot(QStringLiteral("TextureNormal2"), {"texturelayer2normal", "texturenormal2"}, false);
            if (n2Res.isCancelled()) return Core::Result<void>::cancelled(n2Res.message());
            auto h2Res = reuseSlot(QStringLiteral("TextureHeight2"), {"textureblendmodulation", "texturelayer1revealmask", "textureheight2"}, false);
            if (h2Res.isCancelled()) return Core::Result<void>::cancelled(h2Res.message());

            auto r1Res = resolveLegacyVmatLayerRoughnessAndMetalness(
                vmatRelPath, effectiveVmt, layer0Tex, input, 1,
                QStringLiteral("TextureRoughness1"), QStringLiteral("TextureMetalness1"), true,
                {"texturelayer1roughness", "textureroughness1", "textureroughness"},
                {"texturemetalness1", "texturelayer1metalness", "texturemetalness"},
                exportedPaths);
            if (r1Res.isCancelled()) return r1Res;

            auto r2Res = resolveLegacyVmatLayerRoughnessAndMetalness(
                vmatRelPath, effectiveVmt, layer0Tex, input, 2,
                QStringLiteral("TextureRoughness2"), QStringLiteral("TextureMetalness2"), true,
                {"texturelayer2roughness", "textureroughness2"},
                {"texturemetalness2", "texturelayer2metalness"},
                exportedPaths);
            if (r2Res.isCancelled()) return r2Res;

            auto ao1Res = reuseSlot(QStringLiteral("TextureAmbientOcclusion1"), {"texturelayer1ambientocclusion", "textureambientocclusion1"}, false, false, false, {}, true);
            if (ao1Res.isCancelled()) return Core::Result<void>::cancelled(ao1Res.message());
            auto ao2Res = reuseSlot(QStringLiteral("TextureAmbientOcclusion2"), {"texturelayer2ambientocclusion", "textureambientocclusion2"}, false, false, false, {}, true);
            if (ao2Res.isCancelled()) return Core::Result<void>::cancelled(ao2Res.message());
            break;
        }

        case TS::CsgoLightmapped4WayBlend: {
            for (int layer = 1; layer <= 4; ++layer) {
                const QString colorRole = QStringLiteral("TextureLayer%1Color").arg(layer);
                const QString normalRole = QStringLiteral("TextureLayer%1Normal").arg(layer);
                const QString roughRole = QStringLiteral("TextureLayer%1Roughness").arg(layer);
                const QByteArray cKey = colorRole.toLower().toLatin1();
                const QByteArray nKey = normalRole.toLower().toLatin1();
                const QByteArray rKey = roughRole.toLower().toLatin1();

                auto cRes = reuseSlot(colorRole, {cKey.constData()}, layer == 1);
                if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
                if (primaryMissingFailed) return Core::Result<void>::success();

                auto nRes = reuseSlot(normalRole, {nKey.constData()}, false);
                if (nRes.isCancelled()) return Core::Result<void>::cancelled(nRes.message());

                auto rRes = resolveLegacyVmatLayerRoughnessAndMetalness(
                    vmatRelPath, effectiveVmt, layer0Tex, input, layer,
                    roughRole, {}, false,
                    {rKey.constData()}, {}, exportedPaths);
                if (rRes.isCancelled()) return rRes;
            }
            if (!effectiveVmt.normalizedTexturePath(QStringLiteral("$detail")).isEmpty()) {
                auto dRes = reuseSlot(QStringLiteral("TextureDetail"), {"texturedetail", "texturelayer1detail"}, false);
                if (dRes.isCancelled()) return Core::Result<void>::cancelled(dRes.message());
                if (!dRes.value()) {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Detail texture is missing in '%1'; skipping detail layer").arg(vmatRelPath);
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                }
            }
            break;
        }

        case TS::CsgoComplex: {
            const bool wantAlpha = effectiveVmt.boolParam(QStringLiteral("$alphatest"))
                || effectiveVmt.boolParam(QStringLiteral("$translucent"));
            auto cRes = reuseSlot(
                QStringLiteral("TextureColor"),
                {"texturecolor", "texturelayer1color", "texturecolor1"},
                true,
                /*allowMksAtlas=*/true,
                /*wantMksAlpha=*/wantAlpha,
                QStringLiteral("TextureTranslucency"));
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto nRes = reuseSlot(QStringLiteral("TextureNormal"), {"texturenormal", "texturelayer1normal", "texturenormal1"}, false);
            if (nRes.isCancelled()) return Core::Result<void>::cancelled(nRes.message());

            auto rRes = resolveLegacyVmatLayerRoughnessAndMetalness(
                vmatRelPath, effectiveVmt, layer0Tex, input, 1,
                QStringLiteral("TextureRoughness"), QStringLiteral("TextureMetalness"),
                !effectiveVmt.boolParam(QStringLiteral("$additive")),
                {"textureroughness", "texturelayer1roughness", "textureroughness1"},
                {"texturemetalness", "texturelayer1metalness", "texturemetalness1"},
                exportedPaths);
            if (rRes.isCancelled()) return rRes;

            auto tRes = ensureTranslucencySlot(
                QStringLiteral("TextureTranslucency"),
                {"texturetranslucency", "texturelayer1translucency", "texturetranslucency1"},
                wantAlpha);
            if (tRes.isCancelled()) return tRes;

            if (effectiveVmt.boolParam(QStringLiteral("$selfillum"))
                || !effectiveVmt.normalizedTexturePath(QStringLiteral("$selfillummask")).isEmpty()) {
                auto siRes = reuseSlot(
                    QStringLiteral("TextureSelfIllumMask"),
                    {"textureselfillummask", "texturelayer1selfillummask"},
                    false);
                if (siRes.isCancelled()) return Core::Result<void>::cancelled(siRes.message());
                if (!siRes.value()) {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Self-illum mask texture is missing in '%1'; falling back to default full-bright mask")
                        .arg(vmatRelPath);
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                }
            }

            if (!effectiveVmt.normalizedTexturePath(QStringLiteral("$detail")).isEmpty()) {
                auto dRes = reuseSlot(
                    QStringLiteral("TextureDetail"),
                    {"texturedetail", "texturelayer1detail"},
                    false);
                if (dRes.isCancelled()) return Core::Result<void>::cancelled(dRes.message());
                if (!dRes.value()) {
                    const QString warn = QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Detail texture is missing in '%1'; disabling detail texture feature")
                        .arg(vmatRelPath);
                    m_result.warnings.append(warn);
                    m_context.warning(warn);
                }
            }

            if (effectiveVmt.boolParam(QStringLiteral("$blendtintbybasealpha"))) {
                auto tmRes = reuseSlot(QStringLiteral("TextureTintMask"), {"texturetintmask", "texturelayer1tintmask", "texturetintmask1"}, false);
                if (tmRes.isCancelled()) return Core::Result<void>::cancelled(tmRes.message());
            }
            break;
        }

        case TS::CsgoStaticOverlay: {
            const bool wantAlpha = effectiveVmt.boolParam(QStringLiteral("$alphatest"))
                || effectiveVmt.boolParam(QStringLiteral("$translucent"));
            auto cRes = reuseSlot(
                QStringLiteral("TextureColor"),
                {"texturecolor", "texturelayer1color", "texturecolor1"},
                true, true, wantAlpha, QStringLiteral("TextureTranslucency"));
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto tRes = ensureTranslucencySlot(
                QStringLiteral("TextureTranslucency"),
                {"texturetranslucency", "texturelayer1translucency", "texturetranslucency1"},
                wantAlpha);
            if (tRes.isCancelled()) return tRes;

            auto nRes = reuseSlot(QStringLiteral("TextureNormal"), {"texturenormal", "texturelayer1normal", "texturenormal1"}, false);
            if (nRes.isCancelled()) return Core::Result<void>::cancelled(nRes.message());

            auto rRes = resolveLegacyVmatLayerRoughnessAndMetalness(
                vmatRelPath, effectiveVmt, layer0Tex, input, 1,
                QStringLiteral("TextureRoughness"), {}, false,
                {"textureroughness", "texturelayer1roughness", "textureroughness1"}, {}, exportedPaths);
            if (rRes.isCancelled()) return rRes;

            if (effectiveVmt.boolParam(QStringLiteral("$blendtintbybasealpha"))) {
                auto tmRes = reuseSlot(QStringLiteral("TextureTintMask"), {"texturetintmask", "texturelayer1tintmask", "texturetintmask1"}, false);
                if (tmRes.isCancelled()) return Core::Result<void>::cancelled(tmRes.message());
            }
            break;
        }

        case TS::CsgoGlass: {
            auto cRes = reuseSlot(
                QStringLiteral("GlassTintColor"),
                {"glasstintcolor", "texturecolor", "texturelayer1color", "texturecolor1"},
                true);
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto tRes = ensureTranslucencySlot(
                QStringLiteral("GlassMaskTranslucency"),
                {"glassmasktranslucency", "texturetranslucency", "texturelayer1translucency", "texturetranslucency1"},
                false);
            if (tRes.isCancelled()) return tRes;

            auto nRes = reuseSlot(QStringLiteral("TextureNormal"), {"texturenormal", "texturelayer1normal", "texturenormal1"}, false);
            if (nRes.isCancelled()) return Core::Result<void>::cancelled(nRes.message());

            auto rRes = resolveLegacyVmatLayerRoughnessAndMetalness(
                vmatRelPath, effectiveVmt, layer0Tex, input, 1,
                QStringLiteral("TextureRoughness"), {}, false,
                {"textureroughness", "texturelayer1roughness", "textureroughness1"}, {}, exportedPaths);
            if (rRes.isCancelled()) return rRes;
            break;
        }

        case TS::CsgoWaterFancy: {
            auto wRes = reuseSlot(
                QStringLiteral("TextureWavesNormal"),
                {"texturewavesnormal", "texturenormal", "texturelayer1normal", "texturenormal1"},
                true);
            if (wRes.isCancelled()) return Core::Result<void>::cancelled(wRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();
            break;
        }

        case TS::CsgoRefract: {
            auto nRes = reuseSlot(
                QStringLiteral("TextureNormal"),
                {"texturenormal", "texturelayer1normal", "texturenormal1"},
                true);
            if (nRes.isCancelled()) return Core::Result<void>::cancelled(nRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto n2Res = reuseSlot(QStringLiteral("TextureNormal2"), {"texturenormal2", "texturelayer2normal"}, false);
            if (n2Res.isCancelled()) return Core::Result<void>::cancelled(n2Res.message());
            auto ttRes = reuseSlot(QStringLiteral("TextureTintTexture"), {"texturetinttexture", "texturecolor", "texturelayer1color"}, false);
            if (ttRes.isCancelled()) return Core::Result<void>::cancelled(ttRes.message());
            break;
        }

        case TS::CsgoEffects: {
            auto cRes = reuseSlot(QStringLiteral("TextureColor"), {"texturecolor", "texturelayer1color", "texturecolor1"}, true);
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto tRes = ensureTranslucencySlot(
                QStringLiteral("TextureTranslucency"),
                {"texturetranslucency", "texturelayer1translucency", "texturetranslucency1"},
                false);
            if (tRes.isCancelled()) return tRes;

            auto m1Res = reuseSlot(QStringLiteral("TextureMask1"), {"texturemask1", "texturelayer2color"}, false);
            if (m1Res.isCancelled()) return Core::Result<void>::cancelled(m1Res.message());
            break;
        }

        case TS::Cables: {
            auto cRes = reuseSlot(QStringLiteral("TextureColor"), {"texturecolor", "texturelayer1color", "texturecolor1"}, true);
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto nRes = reuseSlot(QStringLiteral("TextureNormal"), {"texturenormal", "texturelayer1normal", "texturenormal1"}, false);
            if (nRes.isCancelled()) return Core::Result<void>::cancelled(nRes.message());
            break;
        }

        case TS::CsgoFoliage: {
            auto cRes = reuseSlot(QStringLiteral("TextureColor"), {"texturecolor", "texturelayer1color", "texturecolor1"}, true);
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto tRes = ensureTranslucencySlot(
                QStringLiteral("TextureTranslucency"),
                {"texturetranslucency", "texturelayer1translucency", "texturetranslucency1"},
                true);
            if (tRes.isCancelled()) return tRes;

            auto rRes = resolveLegacyVmatLayerRoughnessAndMetalness(
                vmatRelPath, effectiveVmt, layer0Tex, input, 1,
                QStringLiteral("TextureRoughness"), {}, false,
                {"textureroughness", "texturelayer1roughness", "textureroughness1"}, {}, exportedPaths);
            if (rRes.isCancelled()) return rRes;
            break;
        }

        case TS::CsgoCharacter: {
            auto cRes = reuseSlot(QStringLiteral("TextureColor"), {"texturecolor", "texturelayer1color", "texturecolor1"}, true);
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto nRes = reuseSlot(QStringLiteral("TextureNormal"), {"texturenormal", "texturelayer1normal", "texturenormal1"}, false);
            if (nRes.isCancelled()) return Core::Result<void>::cancelled(nRes.message());

            auto rRes = resolveLegacyVmatLayerRoughnessAndMetalness(
                vmatRelPath, effectiveVmt, layer0Tex, input, 1,
                QStringLiteral("TextureRoughness"), QStringLiteral("TextureMetalness"), true,
                {"textureroughness", "texturelayer1roughness", "textureroughness1"},
                {"texturemetalness", "texturelayer1metalness", "texturemetalness1"},
                exportedPaths);
            if (rRes.isCancelled()) return rRes;

            const bool wantAlpha = effectiveVmt.boolParam(QStringLiteral("$alphatest"))
                || effectiveVmt.boolParam(QStringLiteral("$translucent"));
            if (wantAlpha) {
                auto tRes = ensureTranslucencySlot(
                    QStringLiteral("TextureTranslucency"),
                    {"texturetranslucency", "texturelayer1translucency", "texturetranslucency1"},
                    true);
                if (tRes.isCancelled()) return tRes;
            }
            break;
        }

        case TS::CsgoEyeball: {
            auto cRes = reuseSlot(QStringLiteral("TextureColor"), {"texturecolor", "texturelayer1color", "texturecolor1"}, true);
            if (cRes.isCancelled()) return Core::Result<void>::cancelled(cRes.message());
            if (primaryMissingFailed) return Core::Result<void>::success();

            auto iRes = reuseSlot(QStringLiteral("TextureIrisMask1"), {"textureirismask1", "textureiris"}, false);
            if (iRes.isCancelled()) return Core::Result<void>::cancelled(iRes.message());
            break;
        }

        case TS::CsgoBlackUnlit:
        case TS::Sky:
        case TS::ExplicitVtexOnly:
        case TS::Skip:
            break;
        }

        // Build clean modern .vmat (without legacy_import) and write atomically.
        auto vmatRes = Domain::Material::MaterialTranslator::buildVmat(
            effectiveVmt, plan, exportedPaths, effectivePolicy, atlasInfo);
        if (vmatRes.isSkipped()) {
            const QString warn = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping '%1': %2").arg(vmatRelPath, vmatRes.message());
            m_result.warnings.append(warn);
            m_context.warning(warn);
            m_result.skippedUnsupported += 1;
            return Core::Result<void>::success();
        }
        if (vmatRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to build .vmat for '%1': %2").arg(vmatRelPath, vmatRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }
        emitMaterialWarnings(vmatRelPath, vmatRes.value().warnings, plan.warnings.size());

        auto writeRes = writeTextFile(vmatRelPath, vmatRes.value().vmatContent);
        if (writeRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to write .vmat '%1': %2").arg(vmatRelPath, writeRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        addCompilableFile(writeRes.value());
        m_result.convertedMaterials += 1;
        return Core::Result<void>::success();
    }

    Core::Result<void> processExplicitSprite(const QString& rawVmtPath)
    {
        if (m_context.isCancelled()) {
            return Core::Result<void>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        const QString vmtRelPath = normalizeMaterialRelativePath(rawVmtPath);
        if (vmtRelPath.isEmpty()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Empty explicit sprite VMT path specified");
            m_result.errors.append(err);
            m_result.failedCount += 1;
            return Core::Result<void>::success();
        }

        auto loadedRes = locateAndReadAsset(vmtRelPath, /*checkCs2Native=*/true);
        if (loadedRes.isCancelled()) {
            return Core::Result<void>::cancelled(loadedRes.message());
        }
        if (loadedRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to read sprite VMT '%1': %2").arg(vmtRelPath, loadedRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        if (loadedRes.value().kind == Domain::Asset::AssetMatchKind::NativeCs2) {
            m_context.info(QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Skipping sprite '%1': already shipped natively in CS2").arg(vmtRelPath));
            m_result.skippedNative += 1;
            return Core::Result<void>::success();
        }
        if (loadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Explicit sprite VMT not found: %1").arg(vmtRelPath);
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        auto parseRes = parseVmtWithPatch(loadedRes.value().bytes, vmtRelPath);
        if (parseRes.isCancelled()) {
            return Core::Result<void>::cancelled(parseRes.message());
        }
        if (parseRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to parse sprite VMT '%1': %2").arg(vmtRelPath, parseRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        emitMaterialWarnings(vmtRelPath, parseRes.value().warnings);
        return convertExplicitSpriteParsed(vmtRelPath, parseRes.value());
    }

    Core::Result<void> processSkybox(const QString& rawSkyName)
    {
        if (m_context.isCancelled()) {
            return Core::Result<void>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        const QString skyName = normalizeSkyboxName(rawSkyName);
        if (skyName.isEmpty()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Empty skybox name specified");
            m_result.errors.append(err);
            m_result.failedCount += 1;
            return Core::Result<void>::success();
        }

        const QString skyVmatRel = QStringLiteral("materials/skybox/%1.vmat").arg(skyName);
        if (!m_options.overwriteNativeAssets && m_options.cs2Index) {
            const QString skyVmtProbe = QStringLiteral("materials/skybox/%1.vmt").arg(skyName);
            if (m_options.cs2Index->hasCs2NativeAsset(skyVmtProbe)
                || m_options.cs2Index->hasCs2NativeAsset(skyVmatRel)) {
                m_context.info(QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Skipping skybox '%1': already shipped natively in CS2").arg(skyName));
                m_result.skippedNative += 1;
                return Core::Result<void>::success();
            }
        }

        static constexpr std::array<Domain::Material::CubeFace, Domain::Material::CubeFaceCount> kFaces = {
            Domain::Material::CubeFace::Front,
            Domain::Material::CubeFace::Back,
            Domain::Material::CubeFace::Left,
            Domain::Material::CubeFace::Right,
            Domain::Material::CubeFace::Up,
            Domain::Material::CubeFace::Down,
        };

        Domain::Material::SkyboxFaces faces;

        for (Domain::Material::CubeFace face : kFaces) {
            if (m_context.isCancelled()) {
                return Core::Result<void>::cancelled(
                    QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
            }

            const QString faceSuffix = Domain::Material::cubeFaceSuffix(face);
            const QString faceVmtRel = QStringLiteral("materials/skybox/%1%2.vmt").arg(skyName, faceSuffix);

            auto vmtLoadedRes = locateAndReadAsset(faceVmtRel, /*checkCs2Native=*/false);
            if (vmtLoadedRes.isCancelled()) {
                return Core::Result<void>::cancelled(vmtLoadedRes.message());
            }
            if (vmtLoadedRes.isFailure() || vmtLoadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Skybox '%1' is missing face VMT: %2").arg(skyName, faceVmtRel);
                m_result.warnings.append(warn);
                m_context.warning(warn);
                continue;
            }

            auto parseRes = parseVmtWithPatch(vmtLoadedRes.value().bytes, faceVmtRel);
            if (parseRes.isCancelled()) {
                return Core::Result<void>::cancelled(parseRes.message());
            }
            if (parseRes.isFailure()) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Failed to parse skybox face VMT '%1': %2").arg(faceVmtRel, parseRes.message());
                m_result.warnings.append(warn);
                m_context.warning(warn);
                continue;
            }

            const Domain::Material::VmtMaterial& faceVmt = parseRes.value();
            Domain::Material::SkyboxFaceTransform faceTransform;
            if (const auto colorOpt = faceVmt.colorParam(QStringLiteral("$color")); colorOpt.has_value()) {
                faceTransform.colorScale = {colorOpt->r, colorOpt->g, colorOpt->b};
            }
            if (const auto transformOpt = faceVmt.transformParam(QStringLiteral("$basetexturetransform"));
                transformOpt.has_value()) {
                faceTransform.uvCenter = transformOpt->center;
                faceTransform.uvScale = transformOpt->scale;
                faceTransform.uvRotateDeg = transformOpt->rotateDeg;
                faceTransform.uvTranslate = transformOpt->translate;
            }

            struct SkyTexCandidate {
                QString path;
                bool isCompressedHdr = false;
                bool isHdrBase = false;
            };
            std::vector<SkyTexCandidate> candidates;
            if (const QString p = faceVmt.normalizedTexturePath(QStringLiteral("$hdrcompressedtexture")); !p.isEmpty()) {
                candidates.push_back({p, true, false});
            }
            if (const QString p = faceVmt.normalizedTexturePath(QStringLiteral("$hdrbasetexture")); !p.isEmpty()) {
                candidates.push_back({p, false, true});
            }
            if (const QString p = faceVmt.normalizedTexturePath(QStringLiteral("$basetexture")); !p.isEmpty()) {
                candidates.push_back({p, false, false});
            }

            QImage decodedFace;
            for (const auto& cand : candidates) {
                auto vtfLoadedRes = locateAndReadAsset(vtfAssetRelativePath(cand.path), /*checkCs2Native=*/false);
                if (vtfLoadedRes.isCancelled()) {
                    return Core::Result<void>::cancelled(vtfLoadedRes.message());
                }
                if (vtfLoadedRes.isFailure() || vtfLoadedRes.value().kind == Domain::Asset::AssetMatchKind::NotFound) {
                    continue;
                }

                const QByteArray& vtfBytes = vtfLoadedRes.value().bytes;
                const std::span<const std::byte> vtfSpan(
                    reinterpret_cast<const std::byte*>(vtfBytes.constData()),
                    static_cast<std::size_t>(vtfBytes.size()));

                Domain::Material::VtfHeaderInfo headerInfo;
                auto headerRes = Domain::Material::VtfCodec::readHeaderFromMemory(vtfSpan, cand.path);
                if (headerRes.isSuccess()) {
                    headerInfo = headerRes.value();
                }

                const bool useHdrPath = cand.isCompressedHdr || cand.isHdrBase || headerInfo.isHdr;
                if (useHdrPath) {
                    Domain::Material::VtfSliceSelector sel;
                    sel.treatAsCompressedHdr = cand.isCompressedHdr;
                    auto floatRes = Domain::Material::VtfCodec::readFloatSlice(vtfSpan, sel, cand.path);
                    if (floatRes.isFailure()) {
                        continue;
                    }
                    auto preRes = Domain::Material::SkyboxCubeBuilder::preprocessHdrFace(
                        floatRes.value(), faceTransform, 0);
                    if (preRes.isSuccess()) {
                        decodedFace = std::move(preRes.value());
                        break;
                    }
                } else {
                    auto ldrRes = Domain::Material::VtfCodec::readSlice(vtfSpan, {}, cand.path);
                    if (ldrRes.isFailure()) {
                        continue;
                    }
                    auto preRes = Domain::Material::SkyboxCubeBuilder::preprocessFace(
                        ldrRes.value(), faceTransform, 0);
                    if (preRes.isSuccess()) {
                        decodedFace = std::move(preRes.value());
                        break;
                    }
                }
            }

            if (decodedFace.isNull()) {
                const QString warn = QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Failed to decode any texture for skybox face '%1'").arg(faceVmtRel);
                m_result.warnings.append(warn);
                m_context.warning(warn);
                continue;
            }

            faces.setFace(face, std::move(decodedFace));
        }

        if (!faces.hasAnyFace()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "No valid skybox faces were found for skybox '%1'").arg(skyName);
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        const QString skyPngRel = QStringLiteral("materials/skybox/%1cube.png").arg(skyName);
        Domain::Material::SkyboxBuildOptions skyOpts;
        skyOpts.skyboxName = skyName;
        skyOpts.skyTextureRelativePath = skyPngRel;
        skyOpts.allowNonSquareFaces = true;

        auto buildRes = Domain::Material::SkyboxCubeBuilder::build(faces, skyOpts);
        if (buildRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to build skybox cubemap '%1': %2").arg(skyName, buildRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        auto pngWriteRes = writePngFile(skyPngRel, buildRes.value().cubeImage);
        if (pngWriteRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to write skybox texture '%1': %2").arg(skyPngRel, pngWriteRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        auto vmatWriteRes = writeTextFile(skyVmatRel, buildRes.value().vmatContent);
        if (vmatWriteRes.isFailure()) {
            const QString err = QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Failed to write skybox .vmat '%1': %2").arg(skyVmatRel, vmatWriteRes.message());
            m_result.errors.append(err);
            m_result.failedCount += 1;
            m_context.warning(err);
            return Core::Result<void>::success();
        }

        addCompilableFile(vmatWriteRes.value());
        m_result.convertedSkyboxes += 1;
        return Core::Result<void>::success();
    }

    const QStringList& newlyCreatedFiles() const noexcept { return m_newlyCreatedFiles; }
    const QStringList& compilableFiles() const noexcept { return m_compilableFiles; }

private:
    void emitMaterialWarnings(
        const QString& assetLabel,
        const QStringList& warnings,
        qsizetype startIndex = 0)
    {
        for (qsizetype i = startIndex; i < warnings.size(); ++i) {
            const QString formatted = QStringLiteral("[%1] %2").arg(assetLabel, warnings.at(i));
            m_result.warnings.append(formatted);
            m_context.warning(formatted);
        }
    }

    QString formatSearchedLocalRoots() const
    {
        QStringList roots;
        for (const auto& r : m_options.localSearchRoots) {
            if (!r.isEmpty()) {
                roots.append(r.toString());
            }
        }
        for (const auto& r : m_options.virtualMaterialRoots) {
            if (!r.isEmpty()) {
                roots.append(r.toString() + QStringLiteral(" (virtual materials root)"));
            }
        }
        for (const auto& p : m_options.extraPackArchives) {
            if (!p.isEmpty()) {
                roots.append(p.toString() + QStringLiteral(" (pack archive)"));
            }
        }
        return roots.join(QStringLiteral("; "));
    }

    struct CachedVmtSource {
        Domain::Asset::AssetMatchKind kind = Domain::Asset::AssetMatchKind::NotFound;
        QByteArray bytes;
        Core::Error::ErrorCode errorCode = Core::Error::ErrorCode::Success;
        QString errorMessage;
        QString errorDetails;
    };

    Core::Result<QByteArray> resolvePatchInclude(const QString& normalizedVmtPath)
    {
        if (m_context.isCancelled()) {
            return Core::Result<QByteArray>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        const auto cachedIt = m_vmtIncludeCache.constFind(normalizedVmtPath);
        if (cachedIt != m_vmtIncludeCache.constEnd()) {
            const CachedVmtSource& cached = cachedIt.value();
            if (cached.errorCode != Core::Error::ErrorCode::Success) {
                return Core::Result<QByteArray>::failure(
                    cached.errorCode,
                    cached.errorMessage,
                    cached.errorDetails);
            }
            if (cached.kind == Domain::Asset::AssetMatchKind::NotFound) {
                return Core::Result<QByteArray>::failure(
                    Core::Error::ErrorCode::FileNotFound,
                    QCoreApplication::translate(
                        "MaterialConvertWorkflow",
                        "Included parent VMT not found: %1").arg(normalizedVmtPath),
                    normalizedVmtPath);
            }
            return Core::Result<QByteArray>::success(cached.bytes);
        }

        // Bypass NativeCs2 skip for Patch parents so custom child materials can inherit stock bases.
        auto loadedRes = locateAndReadAsset(normalizedVmtPath, /*checkCs2Native=*/false);
        if (loadedRes.isCancelled()) {
            return Core::Result<QByteArray>::cancelled(loadedRes.message());
        }

        CachedVmtSource entry;
        if (loadedRes.isFailure()) {
            entry.errorCode = loadedRes.errorCode();
            entry.errorMessage = loadedRes.message();
            entry.errorDetails = loadedRes.details();
            m_vmtIncludeCache.insert(normalizedVmtPath, entry);
            return Core::Result<QByteArray>::failure(
                entry.errorCode,
                entry.errorMessage,
                entry.errorDetails);
        }

        entry.kind = loadedRes.value().kind;
        if (entry.kind == Domain::Asset::AssetMatchKind::NotFound) {
            m_vmtIncludeCache.insert(normalizedVmtPath, entry);
            return Core::Result<QByteArray>::failure(
                Core::Error::ErrorCode::FileNotFound,
                QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Included parent VMT not found: %1").arg(normalizedVmtPath),
                normalizedVmtPath);
        }

        entry.bytes = std::move(loadedRes.value().bytes);
        m_vmtIncludeCache.insert(normalizedVmtPath, entry);
        return Core::Result<QByteArray>::success(entry.bytes);
    }

    Core::Result<Domain::Material::VmtMaterial> parseVmtWithPatch(
        const QByteArray& bytes,
        const QString& vmtRelPath)
    {
        return Domain::Material::VmtParser::parse(
            bytes,
            vmtRelPath,
            [this](const QString& normalizedIncludePath) {
                return resolvePatchInclude(normalizedIncludePath);
            });
    }

    void recordGeneratedFile(const QString& fullPath, bool isNewlyCreated)
    {
        if (!m_generatedFileSet.contains(fullPath)) {
            m_generatedFileSet.insert(fullPath);
            m_result.generatedFiles.append(fullPath);
        }
        if (isNewlyCreated && !m_newlyCreatedFileSet.contains(fullPath)) {
            m_newlyCreatedFileSet.insert(fullPath);
            m_newlyCreatedFiles.append(fullPath);
        }
    }

    void addCompilableFile(const QString& fullPath)
    {
        if (!m_compilableFileSet.contains(fullPath)) {
            m_compilableFileSet.insert(fullPath);
            m_compilableFiles.append(fullPath);
        }
    }

    const MaterialConvertOptions& m_options;
    Domain::Package::PackArchivePool& m_pool;
    const Common::ImportContext& m_context;
    MaterialConvertResult& m_result;

    QHash<QString, CachedVmtSource> m_vmtIncludeCache;
    QHash<QString, Domain::Material::VtfProbeInfo> m_vtfProbeCache;
    QHash<QString, QString> m_exportedTextureCache;
    QHash<QString, CachedAtlasExport> m_exportedAtlasCache;
    QHash<QString, QString> m_remappedRoughnessCache;
    QSet<QString> m_copiedTexturePaths;
    QHash<QString, QString> m_writtenPngKeyByPath;

    QSet<QString> m_generatedFileSet;
    QSet<QString> m_newlyCreatedFileSet;
    QStringList m_newlyCreatedFiles;
    QSet<QString> m_compilableFileSet;
    QStringList m_compilableFiles;
    QSet<QString> m_failedExtraPacks;
};

} // namespace

Core::Result<MaterialConvertResult> MaterialConvertWorkflow::execute(
    const MaterialConvertOptions& options,
    const Common::ImportContext& context)
{
    if (auto cancelCheck = context.checkCancelled(
            QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        cancelCheck.isCancelled()) {
        return Core::Result<MaterialConvertResult>::cancelled(cancelCheck.message());
    }

    if (options.destContentDir.isEmpty()) {
        return Core::Result<MaterialConvertResult>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("MaterialConvertWorkflow", "Destination content directory is empty"));
    }

    if (options.compileResources && options.cs2BaseDir.isEmpty()) {
        return Core::Result<MaterialConvertResult>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("MaterialConvertWorkflow", "CS2 base directory is required when compiling resources"));
    }

    const bool runSkyboxes = !options.regularMaterialsOnly || options.allowExplicitSkyboxes;
    const int spriteCount = options.regularMaterialsOnly ? 0 : options.explicitSpriteVmtPaths.size();
    const int skyboxCount = runSkyboxes ? options.skyboxNames.size() : 0;
    const int materialCount = options.materialRelativePaths.size() + options.legacyVmatInputs.size();
    const int totalRequested = materialCount + spriteCount + skyboxCount;
    if (totalRequested == 0) {
        return Core::Result<MaterialConvertResult>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("MaterialConvertWorkflow", "No materials, sprites, or skyboxes were specified for conversion"));
    }

    // Ensure destination content directory exists before Tier 2 handle validation.
    Core::Error::ExecutionContext destDirCtx{
        .stage = QStringLiteral("Creating destination content directory"),
        .targetPath = options.destContentDir.toString()
    };
    auto destDirRes = Core::Error::ExecutionGuard::guard([&]() -> Core::Result<void> {
        Core::FileSystem::FileSystem::createDirectory(options.destContentDir.toString());
        return Core::Result<void>::success();
    }, destDirCtx);
    if (destDirRes.isFailure()) {
        return Core::Result<MaterialConvertResult>::failure(destDirRes.error(), destDirRes.message());
    }

    Domain::Package::PackArchivePool localPool;
    Domain::Package::PackArchivePool& activePool = options.archivePool ? *options.archivePool : localPool;

    MaterialConvertResult result;
    result.totalRequested = totalRequested;

    MaterialWorkflowSession session(options, activePool, context, result);

    const double conversionWeight = options.compileResources ? 0.75 : 1.0;
    int processedCount = 0;

    auto rollbackIfEnabled = [&]() {
        if (options.cleanupOnFailure) {
            cleanupNewlyCreatedFiles(session.newlyCreatedFiles(), options.destContentDir, context);
        }
    };

    context.info(QCoreApplication::translate(
        "MaterialConvertWorkflow",
        "Starting material conversion (%1 material(s), %2 sprite(s), %3 skybox(es))")
        .arg(materialCount)
        .arg(spriteCount)
        .arg(skyboxCount));

    // Track A: Regular VMT materials
    for (const QString& vmtPath : options.materialRelativePaths) {
        if (context.isCancelled()) {
            rollbackIfEnabled();
            return Core::Result<MaterialConvertResult>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        auto itemRes = session.processRegularMaterial(vmtPath);
        if (itemRes.isCancelled()) {
            rollbackIfEnabled();
            return Core::Result<MaterialConvertResult>::cancelled(itemRes.message());
        }

        ++processedCount;
        context.updateProgress(conversionWeight * (static_cast<double>(processedCount) / totalRequested));
    }

    // Track D: Legacy source1import VMAT materials (direct reuse of already-converted textures)
    for (const LegacyVmatInput& vmatInput : options.legacyVmatInputs) {
        if (context.isCancelled()) {
            rollbackIfEnabled();
            return Core::Result<MaterialConvertResult>::cancelled(
                QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
        }

        auto itemRes = session.processLegacyVmat(vmatInput);
        if (itemRes.isCancelled()) {
            rollbackIfEnabled();
            return Core::Result<MaterialConvertResult>::cancelled(itemRes.message());
        }

        ++processedCount;
        context.updateProgress(conversionWeight * (static_cast<double>(processedCount) / totalRequested));
    }

    // Track B: Explicit Sprite VMTs -> .vtex (+ .mks when multi-frame or sheet)
    if (!options.regularMaterialsOnly) {
        for (const QString& spriteVmtPath : options.explicitSpriteVmtPaths) {
            if (context.isCancelled()) {
                rollbackIfEnabled();
                return Core::Result<MaterialConvertResult>::cancelled(
                    QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
            }

            auto itemRes = session.processExplicitSprite(spriteVmtPath);
            if (itemRes.isCancelled()) {
                rollbackIfEnabled();
                return Core::Result<MaterialConvertResult>::cancelled(itemRes.message());
            }

            ++processedCount;
            context.updateProgress(conversionWeight * (static_cast<double>(processedCount) / totalRequested));
        }
    }

    // Track C: Skyboxes -> 4x3 .png + sky.vfx .vmat
    if (runSkyboxes) {
        for (const QString& skyboxName : options.skyboxNames) {
            if (context.isCancelled()) {
                rollbackIfEnabled();
                return Core::Result<MaterialConvertResult>::cancelled(
                    QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
            }

            auto itemRes = session.processSkybox(skyboxName);
            if (itemRes.isCancelled()) {
                rollbackIfEnabled();
                return Core::Result<MaterialConvertResult>::cancelled(itemRes.message());
            }

            ++processedCount;
            context.updateProgress(conversionWeight * (static_cast<double>(processedCount) / totalRequested));
        }
    }

    if (context.isCancelled()) {
        rollbackIfEnabled();
        return Core::Result<MaterialConvertResult>::cancelled(
            QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion was cancelled"));
    }

    // Single batch compilation via ResourceCompilerTool
    const QStringList& compilableFiles = session.compilableFiles();
    if (options.compileResources && !compilableFiles.isEmpty()) {
        const Core::Path::FilesystemPath rcExe =
            Domain::Tool::Cs2PathLayout::resourceCompilerExecutable(options.cs2BaseDir);

        auto compileRes = context.runStep(
            QCoreApplication::translate(
                "MaterialConvertWorkflow",
                "Compiling %1 generated material/texture resource(s)")
                .arg(compilableFiles.size()),
            1.0,
            [&]() -> Core::Result<Domain::Tool::ResourceCompilerToolResult> {
                Domain::Tool::ResourceCompilerOptions rcOptions;
                rcOptions.gameDir = Domain::Tool::Cs2PathLayout::gameDirectory(options.cs2BaseDir);
                rcOptions.inputFiles = compilableFiles;
                rcOptions.forceCompile = true;
                rcOptions.verbose = true;
                rcOptions.cancellationToken = context.token();

                return Domain::Tool::ResourceCompilerTool::compileResources(
                    rcExe, rcOptions, context.loggingContext());
            });

        if (compileRes.isCancelled()) {
            rollbackIfEnabled();
            return Core::Result<MaterialConvertResult>::cancelled(compileRes.message());
        }

        if (compileRes.isFailure()) {
            const auto& rcData = compileRes.valueOr(Domain::Tool::ResourceCompilerToolResult{});
            result.compiledAssetPaths = rcData.compiledAssetPaths;
            result.compiledCount = !rcData.compiledAssetPaths.isEmpty()
                ? rcData.compiledAssetPaths.size()
                : rcData.compiledCount;
            result.failedCount += rcData.failedCount;
            result.errors.append(rcData.compileErrors);
            if (rcData.compileErrors.isEmpty()) {
                result.errors.append(compileRes.message());
            }

            rollbackIfEnabled();
            return Core::Result<MaterialConvertResult>::failure(
                compileRes.error(),
                QCoreApplication::translate(
                    "MaterialConvertWorkflow",
                    "Resource compilation failed: %1").arg(compileRes.message()),
                result);
        }

        const auto& rcData = compileRes.value();
        result.compiledAssetPaths = rcData.compiledAssetPaths;
        result.compiledCount = !rcData.compiledAssetPaths.isEmpty()
            ? rcData.compiledAssetPaths.size()
            : rcData.compiledCount;
        result.failedCount += rcData.failedCount;
        result.errors.append(rcData.compileErrors);
    }

    context.updateProgress(1.0);
    context.info(QCoreApplication::translate(
        "MaterialConvertWorkflow",
        "Material conversion completed: %1 material(s), %2 sprite(s), %3 skybox(es), %4 skipped native, %5 skipped unsupported, %6 failed, %7 compiled")
        .arg(result.convertedMaterials)
        .arg(result.convertedSprites)
        .arg(result.convertedSkyboxes)
        .arg(result.skippedNative)
        .arg(result.skippedUnsupported)
        .arg(result.failedCount)
        .arg(result.compiledCount));

    return Core::Result<MaterialConvertResult>::success(
        std::move(result),
        QCoreApplication::translate("MaterialConvertWorkflow", "Material conversion completed"));
}

} // namespace Workflow::Material
