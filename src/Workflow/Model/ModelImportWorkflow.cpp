#include "Workflow/Model/ModelImportWorkflow.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>
#include <algorithm>
#include <cstring>
#include <optional>
#include <queue>

#include "Core/FileSystem/FileSystem.h"
#include "Core/Path/PathUtils.h"
#include "Domain/Asset/AssetLocateStrategy.h"
#include "Domain/Asset/AssetPath.h"
#include "Domain/Model/CharacterRigRetargeter.h"
#include "Domain/Model/Cs2CharacterSkeletonLoader.h"
#include "Domain/Model/ModelFbxWriter.h"
#include "Domain/Model/ModelTypes.h"
#include "Domain/Model/ModelVmdlWriter.h"
#include "Domain/Model/Source1ModelParser.h"
#include "Domain/Package/PackArchive.h"
#include "Domain/Package/PackArchivePool.h"
#include "Domain/Package/VpkIndex.h"
#include "Domain/Tool/Cs2PathLayout.h"
#include "Domain/Tool/ResourceCompilerTool.h"
#include "Workflow/Material/MaterialConvertOptions.h"
#include "Workflow/Material/MaterialConvertWorkflow.h"

namespace Workflow::Model {
namespace {

using Core::Path::FilesystemPath;
using Domain::Asset::AssetLocateStrategy;
using Domain::Asset::AssetMatchKind;
using Domain::Asset::AssetPath;
using Domain::Model::CharacterRigMode;
using Domain::Model::CharacterRigRetargeter;
using Domain::Model::Cs2CharacterSkeletonLoader;
using Domain::Model::Cs2OfficialSkeleton;
using Domain::Model::FbxRenderMeshWriteRequest;
using Domain::Model::ModelAsset;
using Domain::Model::ModelFbxWriter;
using Domain::Model::ModelVmdlWriter;
using Domain::Model::RawModelInputs;
using Domain::Model::Source1ModelParser;
using Domain::Model::VmdlAnimEntry;
using Domain::Model::VmdlMaterialGroup;
using Domain::Model::VmdlMaterialRemap;
using Domain::Model::VmdlRenderMeshEntry;
using Domain::Model::VmdlWriteRequest;
using Domain::Package::PackArchivePool;

QString sanitizeIdentifier(QString name) {
    name = Core::Path::PathUtils::sanitizeFilename(name.trimmed(), QStringLiteral("_"));
    name.replace(QLatin1Char(' '), QLatin1Char('_'));
    name.replace(QLatin1Char('.'), QLatin1Char('_'));
    if (name.isEmpty()) {
        return QStringLiteral("unnamed");
    }
    return name;
}

bool readFileBytes(const FilesystemPath& path, QByteArray& outBytes) {
    QFile file(path.toString());
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    outBytes = file.readAll();
    return true;
}

QByteArray bytesFromStdVector(const std::vector<std::byte>& vec) {
    if (vec.empty()) {
        return {};
    }
    QByteArray out(static_cast<qsizetype>(vec.size()), Qt::Uninitialized);
    std::memcpy(out.data(), vec.data(), vec.size());
    return out;
}

/**
 * @brief Reads a game-relative asset into memory following priority order:
 *        explicit override -> sibling directory -> localSearchRoots -> extraPackArchives -> searchTargets.
 */
Core::Result<QByteArray> readAssetBytes(
    const QString& rawRelPath,
    const std::optional<FilesystemPath>& directOverride,
    const std::optional<FilesystemPath>& siblingDir,
    const ModelImportOptions& options,
    PackArchivePool& pool,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<QByteArray>::cancelled();
    }

    const QString relPath = AssetLocateStrategy::normalizeRelativePath(rawRelPath);
    if (relPath.isEmpty()) {
        return Core::Result<QByteArray>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("ModelImportWorkflow", "Empty asset relative path."));
    }

    // 1. Direct override file (e.g. external loose .mdl)
    if (directOverride.has_value() && !directOverride->isEmpty()) {
        QByteArray data;
        if (readFileBytes(*directOverride, data)) {
            return Core::Result<QByteArray>::success(std::move(data));
        }
    }

    // 2. Sibling file next to an external loose .mdl (e.g. foo.vvd next to foo.mdl)
    if (siblingDir.has_value() && !siblingDir->isEmpty()) {
        const QString fileName = QFileInfo(relPath).fileName();
        const auto candidate = siblingDir->resolveBelow(fileName);
        if (candidate.has_value() && Core::FileSystem::FileSystem::isFile(candidate->toString())) {
            QByteArray data;
            if (readFileBytes(*candidate, data)) {
                return Core::Result<QByteArray>::success(std::move(data));
            }
        }
    }

    // 3. Local search roots (parent dirs of external models/ or materials/ hierarchies)
    for (const auto& root : options.localSearchRoots) {
        if (token.isCancelled()) {
            return Core::Result<QByteArray>::cancelled();
        }
        const auto candidate = root.resolveBelow(relPath);
        if (candidate.has_value() && Core::FileSystem::FileSystem::isFile(candidate->toString())) {
            QByteArray data;
            if (readFileBytes(*candidate, data)) {
                return Core::Result<QByteArray>::success(std::move(data));
            }
        }
    }

    // 4. Extra pack archives (e.g. BSP embedded Pakfiles)
    for (const auto& packPath : options.extraPackArchives) {
        if (token.isCancelled()) {
            return Core::Result<QByteArray>::cancelled();
        }
        auto archRes = pool.getOrOpen(packPath, token);
        if (archRes.isCancelled()) {
            return Core::Result<QByteArray>::cancelled();
        }
        if (archRes.isSuccess() && archRes.value()) {
            auto entryRes = archRes.value()->readEntry(relPath);
            if (entryRes.isSuccess()) {
                return Core::Result<QByteArray>::success(bytesFromStdVector(entryRes.value()));
            }
        }
    }

    // 5. Standard Source 1 search targets (loose files + VPKs via VpkIndex)
    auto locRes = AssetLocateStrategy::locate(
        relPath,
        options.searchTargets,
        pool,
        options.vpkIndex.get(),
        nullptr,
        token);
    if (locRes.isCancelled()) {
        return Core::Result<QByteArray>::cancelled();
    }
    if (locRes.isFailure()) {
        return Core::Result<QByteArray>::failure(locRes.error());
    }

    const auto& outcome = locRes.value();
    if (outcome.kind == AssetMatchKind::LooseFile && outcome.location.has_value()) {
        QByteArray data;
        if (readFileBytes(outcome.location->looseFilePath, data)) {
            return Core::Result<QByteArray>::success(std::move(data));
        }
    } else if (outcome.kind == AssetMatchKind::PackEntry && outcome.location.has_value()) {
        auto archRes = pool.getOrOpen(outcome.location->sourceTargetPath, token);
        if (archRes.isCancelled()) {
            return Core::Result<QByteArray>::cancelled();
        }
        if (archRes.isSuccess() && archRes.value()) {
            auto entryRes = archRes.value()->readEntry(outcome.location->relativePath);
            if (entryRes.isSuccess()) {
                return Core::Result<QByteArray>::success(bytesFromStdVector(entryRes.value()));
            }
            return Core::Result<QByteArray>::failure(entryRes.error());
        }
        return Core::Result<QByteArray>::failure(archRes.error());
    }

    return Core::Result<QByteArray>::failure(
        Core::Error::ErrorCode::EntryNotFound,
        QCoreApplication::translate("ModelImportWorkflow", "Asset not found: %1").arg(relPath),
        relPath);
}

/**
 * @brief Checks if a material .vmt exists in any source (localSearchRoots, extraPackArchives, searchTargets, or CS2 native).
 */
bool materialCandidateExists(
    const QString& candidateVmtRelPath,
    const ModelImportOptions& options,
    PackArchivePool& pool,
    const Core::Async::CancellationToken& token)
{
    for (const auto& root : options.localSearchRoots) {
        const auto resolved = root.resolveBelow(candidateVmtRelPath);
        if (resolved.has_value() && Core::FileSystem::FileSystem::isFile(resolved->toString())) {
            return true;
        }
    }

    for (const auto& packPath : options.extraPackArchives) {
        auto archRes = pool.getOrOpen(packPath, token);
        if (archRes.isSuccess() && archRes.value()) {
            auto hasRes = archRes.value()->hasEntry(candidateVmtRelPath, token);
            if (hasRes.isSuccess() && hasRes.value()) {
                return true;
            }
        }
    }

    auto locRes = AssetLocateStrategy::locate(
        candidateVmtRelPath,
        options.searchTargets,
        pool,
        options.vpkIndex.get(),
        options.overwriteNativeAssets ? nullptr : options.cs2Index.get(),
        token);
    if (locRes.isSuccess() && locRes.value().kind != AssetMatchKind::NotFound) {
        return true;
    }

    return false;
}

QStringList buildMaterialVmtCandidates(
    const QString& rawTexName,
    const QStringList& cdMaterials)
{
    QString texName = AssetLocateStrategy::normalizeRelativePath(rawTexName.trimmed());
    if (texName.endsWith(QLatin1String(".vmt"), Qt::CaseInsensitive)) {
        texName.chop(4);
    }
    if (texName.isEmpty()) {
        return {};
    }

    QStringList candidates;
    auto addCandidate = [&](const QString& rel) {
        const QString normalized = AssetPath::normalizeAssetRelativePath(rel, u"materials/", u".vmt");
        if (!normalized.isEmpty() && !candidates.contains(normalized)) {
            candidates.append(normalized);
        }
    };

    if (texName.contains(QLatin1Char('/'))) {
        addCandidate(texName);
    }

    for (const QString& rawCd : cdMaterials) {
        QString cd = AssetLocateStrategy::normalizeRelativePath(rawCd.trimmed());
        while (cd.endsWith(QLatin1Char('/'))) {
            cd.chop(1);
        }
        addCandidate(cd.isEmpty() ? texName : (cd + QLatin1Char('/') + texName));
    }

    if (candidates.isEmpty()) {
        addCandidate(texName);
    }
    return candidates;
}

QString resolveMaterialVmtPath(
    const QString& rawTexName,
    const QStringList& cdMaterials,
    const ModelImportOptions& options,
    PackArchivePool& pool,
    const Core::Async::CancellationToken& token)
{
    const QStringList candidates = buildMaterialVmtCandidates(rawTexName, cdMaterials);

    for (const QString& cand : candidates) {
        if (token.isCancelled()) {
            return {};
        }
        if (materialCandidateExists(cand, options, pool, token)) {
            return cand;
        }
    }

    // Fallback probe: check whether any candidate already exists in CS2 native VPK or addon content (.vmat)
    for (const QString& cand : candidates) {
        if (token.isCancelled()) {
            return {};
        }
        const QString candVmat = AssetPath::replaceExtension(cand, u".vmat");
        if (options.cs2Index && options.cs2Index->hasCs2NativeAsset(candVmat)) {
            return cand;
        }
        const auto diskOpt = options.destContentDir.resolveBelow(candVmat);
        if (diskOpt.has_value() && Core::FileSystem::FileSystem::isFile(diskOpt->toString())) {
            return cand;
        }
    }

    return {};
}

QString defaultCandidateVmtPath(
    const QString& rawTexName,
    const QStringList& cdMaterials)
{
    const QStringList candidates = buildMaterialVmtCandidates(rawTexName, cdMaterials);
    return candidates.isEmpty() ? QString() : candidates.first();
}

struct PreparedModel {
    QString relMdlPath;
    ModelAsset asset;
    QStringList fbxMaterialNames;
    QVector<VmdlMaterialRemap> defaultMaterialRemaps;
    QVector<VmdlMaterialGroup> extraMaterialGroups;
    bool skipCompile = false;
    QStringList missingMaterials;
};

void cleanupCreatedFiles(const QStringList& createdFiles) {
    for (auto it = createdFiles.crbegin(); it != createdFiles.crend(); ++it) {
        QFile::remove(*it);
    }
}

} // namespace

Core::Result<ModelImportResult> ModelImportWorkflow::execute(
    const ModelImportOptions& options,
    const Common::ImportContext& context)
{
    if (context.isCancelled()) {
        return Core::Result<ModelImportResult>::cancelled();
    }

    if (options.destContentDir.isEmpty()) {
        return Core::Result<ModelImportResult>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("ModelImportWorkflow", "Destination addon content directory is empty."));
    }

    if (options.compileResources && options.cs2BaseDir.isEmpty()) {
        return Core::Result<ModelImportResult>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("ModelImportWorkflow", "CS2 base directory is required for resource compilation."));
    }

    // Deduplicate and normalize requested model paths
    QStringList normalizedModels;
    QSet<QString> seenModels;
    normalizedModels.reserve(options.modelRelativePaths.size());
    for (const QString& rawPath : options.modelRelativePaths) {
        const QString norm = AssetPath::normalizeAssetRelativePath(rawPath, u"models/", u".mdl");
        if (!norm.isEmpty() && !seenModels.contains(norm)) {
            seenModels.insert(norm);
            normalizedModels.append(norm);
        }
    }

    ModelImportResult result;
    result.totalRequested = static_cast<int>(normalizedModels.size());
    if (normalizedModels.isEmpty()) {
        return Core::Result<ModelImportResult>::success(
            std::move(result),
            QCoreApplication::translate("ModelImportWorkflow", "No models were requested for import."));
    }

    // Build normalized direct override lookup
    QHash<QString, FilesystemPath> normalizedOverrides;
    for (auto it = options.directModelOverrides.cbegin(); it != options.directModelOverrides.cend(); ++it) {
        normalizedOverrides.insert(AssetPath::normalizeAssetRelativePath(it.key(), u"models/", u".mdl"), it.value());
    }

    // Single shared PackArchivePool across all stages (and forwarded to MaterialConvertWorkflow)
    PackArchivePool localPool;
    PackArchivePool& pool = options.archivePool ? *options.archivePool : localPool;

    QStringList createdFiles;
    auto rollbackIfNeeded = [&]() {
        if (options.cleanupOnFailure && !createdFiles.isEmpty()) {
            cleanupCreatedFiles(createdFiles);
            createdFiles.clear();
        }
    };

    // =========================================================================
    // Stage 1: Load CS2 official 86-bone skeleton once when CharacterRigMode != Off
    // =========================================================================
    Cs2OfficialSkeleton cs2OfficialSkeleton;
    if (options.convertConfig.characterRigMode != CharacterRigMode::Off) {
        context.updateCurrentMessage(
            QCoreApplication::translate("ModelImportWorkflow", "Loading CS2 official 86-bone character skeleton..."));
        const FilesystemPath cs2GameDir = Domain::Tool::Cs2PathLayout::gameDirectory(options.cs2BaseDir);
        auto skelRes = Cs2CharacterSkeletonLoader::loadFromCs2GameDir(cs2GameDir, &pool, context.token());
        if (skelRes.isCancelled()) {
            return Core::Result<ModelImportResult>::cancelled();
        }
        if (skelRes.isFailure()) {
            return Core::Result<ModelImportResult>::failure(skelRes.error());
        }
        cs2OfficialSkeleton = std::move(skelRes.value());
        context.info(QCoreApplication::translate("ModelImportWorkflow", "Loaded CS2 official 86-bone skeleton from %1.")
                         .arg(cs2OfficialSkeleton.sourceVmdlPath));
    }
    context.updateProgress(0.05);

    // =========================================================================
    // Stages 2-4: Locate & read binaries, parse MDL/VVD/VTX/PHY/ANI + $includemodel,
    //             and apply CharacterRigRetargeter when enabled
    // =========================================================================
    QVector<PreparedModel> preparedModels;
    preparedModels.reserve(normalizedModels.size());

    const int totalModels = static_cast<int>(normalizedModels.size());
    for (int idx = 0; idx < totalModels; ++idx) {
        if (context.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }

        const QString& relMdlPath = normalizedModels[idx];
        context.updateCurrentMessage(
            QCoreApplication::translate("ModelImportWorkflow", "Parsing model (%1/%2): %3")
                .arg(idx + 1)
                .arg(totalModels)
                .arg(relMdlPath));

        // Stage 2a: Skip CS2 native .vmdl_c when !overwriteNativeAssets
        if (!options.overwriteNativeAssets && options.cs2Index && options.cs2Index->hasCs2NativeAsset(relMdlPath)) {
            ++result.skippedNative;
            context.info(QCoreApplication::translate("ModelImportWorkflow", "Skipped CS2 native model: %1").arg(relMdlPath));
            continue;
        }

        // Stage 2b: Read .mdl and companion files directly into memory
        std::optional<FilesystemPath> directOverride;
        std::optional<FilesystemPath> siblingDir;
        if (auto it = normalizedOverrides.constFind(relMdlPath); it != normalizedOverrides.constEnd()) {
            directOverride = it.value();
            siblingDir = FilesystemPath(QFileInfo(it.value().toString()).absolutePath());
        }

        auto mdlRes = readAssetBytes(relMdlPath, directOverride, siblingDir, options, pool, context.token());
        if (mdlRes.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }
        if (mdlRes.isFailure()) {
            ++result.failedModels;
            const QString errMsg = QCoreApplication::translate("ModelImportWorkflow", "Failed to read model '%1': %2")
                                       .arg(relMdlPath, mdlRes.message());
            result.errors.append(errMsg);
            context.error(errMsg);
            continue;
        }

        const QString stem = AssetPath::replaceExtension(relMdlPath, {});
        QByteArray vvdBytes;
        QByteArray vtxBytes;
        QByteArray phyBytes;
        QByteArray aniBytes;

        if (auto r = readAssetBytes(stem + QStringLiteral(".vvd"), std::nullopt, siblingDir, options, pool, context.token()); r.isSuccess()) {
            vvdBytes = std::move(r.value());
        } else if (r.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }

        if (auto r = readAssetBytes(stem + QStringLiteral(".dx90.vtx"), std::nullopt, siblingDir, options, pool, context.token()); r.isSuccess()) {
            vtxBytes = std::move(r.value());
        } else if (r.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }

        if (options.convertConfig.importPhysics) {
            if (auto r = readAssetBytes(stem + QStringLiteral(".phy"), std::nullopt, siblingDir, options, pool, context.token()); r.isSuccess()) {
                phyBytes = std::move(r.value());
            } else if (r.isCancelled()) {
                rollbackIfNeeded();
                return Core::Result<ModelImportResult>::cancelled();
            }
        }

        if (options.convertConfig.importAnimations) {
            if (auto r = readAssetBytes(stem + QStringLiteral(".ani"), std::nullopt, siblingDir, options, pool, context.token()); r.isSuccess()) {
                aniBytes = std::move(r.value());
            } else if (r.isCancelled()) {
                rollbackIfNeeded();
                return Core::Result<ModelImportResult>::cancelled();
            }
        }

        // Stage 3a: Parse Source 1 model binaries
        RawModelInputs rawInputs;
        rawInputs.mdlBytes = mdlRes.value();
        rawInputs.vvdBytes = vvdBytes;
        rawInputs.vtxBytes = vtxBytes;
        rawInputs.phyBytes = phyBytes;
        rawInputs.aniBytes = aniBytes;
        rawInputs.sourceDisplayPath = relMdlPath;

        auto parseRes = Source1ModelParser::parse(rawInputs, options.convertConfig, context.token());
        if (parseRes.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }
        if (parseRes.isFailure()) {
            ++result.failedModels;
            const QString errMsg = QCoreApplication::translate("ModelImportWorkflow", "Failed to parse model '%1': %2")
                                       .arg(relMdlPath, parseRes.message());
            result.errors.append(errMsg);
            context.error(errMsg);
            continue;
        }

        ModelAsset asset = std::move(parseRes.value());
        for (const QString& w : asset.warnings) {
            result.warnings.append(QStringLiteral("[%1] %2").arg(relMdlPath, w));
        }

        // Stage 3b: Recursive $includemodel shared animation merge (Off mode only)
        if (options.convertConfig.characterRigMode == CharacterRigMode::Off
            && options.convertConfig.importAnimations
            && !asset.includeModelPaths.isEmpty()) {
            QSet<QString> visitedIncludes;
            visitedIncludes.insert(relMdlPath);
            if (!asset.canonicalModelPath.isEmpty()) {
                visitedIncludes.insert(asset.canonicalModelPath);
            }

            QSet<QString> existingSeqNames;
            for (const auto& seq : asset.sequences) {
                existingSeqNames.insert(seq.name.toLower());
            }

            std::queue<QString> includeQueue;
            for (const QString& inc : asset.includeModelPaths) {
                const QString normInc = AssetPath::normalizeAssetRelativePath(inc, u"models/", u".mdl");
                if (!visitedIncludes.contains(normInc)) {
                    visitedIncludes.insert(normInc);
                    includeQueue.push(normInc);
                }
            }

            constexpr int kMaxIncludeModels = 32;
            int processedIncludes = 0;
            while (!includeQueue.empty() && processedIncludes < kMaxIncludeModels) {
                if (context.isCancelled()) {
                    rollbackIfNeeded();
                    return Core::Result<ModelImportResult>::cancelled();
                }
                const QString incPath = includeQueue.front();
                includeQueue.pop();
                ++processedIncludes;

                auto incMdlRes = readAssetBytes(incPath, std::nullopt, siblingDir, options, pool, context.token());
                if (incMdlRes.isCancelled()) {
                    rollbackIfNeeded();
                    return Core::Result<ModelImportResult>::cancelled();
                }
                if (incMdlRes.isFailure()) {
                    continue;
                }

                const QString incStem = AssetPath::replaceExtension(incPath, {});
                QByteArray incAniBytes;
                if (auto r = readAssetBytes(incStem + QStringLiteral(".ani"), std::nullopt, siblingDir, options, pool, context.token()); r.isSuccess()) {
                    incAniBytes = std::move(r.value());
                } else if (r.isCancelled()) {
                    rollbackIfNeeded();
                    return Core::Result<ModelImportResult>::cancelled();
                }

                // Discover nested $includemodel references cheaply
                RawModelInputs headerOnlyInputs;
                headerOnlyInputs.mdlBytes = incMdlRes.value();
                Domain::Model::ModelConvertConfig headerOnlyCfg;
                headerOnlyCfg.importPhysics = false;
                headerOnlyCfg.importAnimations = false;
                if (auto nestedRes = Source1ModelParser::parse(headerOnlyInputs, headerOnlyCfg, context.token()); nestedRes.isSuccess()) {
                    for (const QString& nestedInc : nestedRes.value().includeModelPaths) {
                        const QString normNested = AssetPath::normalizeAssetRelativePath(nestedInc, u"models/", u".mdl");
                        if (!visitedIncludes.contains(normNested)) {
                            visitedIncludes.insert(normNested);
                            includeQueue.push(normNested);
                        }
                    }
                }

                auto extAnimRes = Source1ModelParser::parseExternalIncludeAnimations(
                    incMdlRes.value(),
                    incAniBytes,
                    asset.bones,
                    context.token());
                if (extAnimRes.isCancelled()) {
                    rollbackIfNeeded();
                    return Core::Result<ModelImportResult>::cancelled();
                }
                if (extAnimRes.isSuccess()) {
                    for (auto& seq : extAnimRes.value()) {
                        const QString key = seq.name.toLower();
                        if (!existingSeqNames.contains(key)) {
                            existingSeqNames.insert(key);
                            asset.sequences.append(std::move(seq));
                        }
                    }
                }
            }
        }

        // Stage 4: Character Rig Retargeting (when CharacterRigMode != Off)
        if (options.convertConfig.characterRigMode != CharacterRigMode::Off) {
            auto retargetRes = CharacterRigRetargeter::retarget(
                asset,
                cs2OfficialSkeleton,
                options.convertConfig.characterRigMode);
            if (retargetRes.isFailure()) {
                ++result.failedModels;
                const QString errMsg = QCoreApplication::translate("ModelImportWorkflow", "Character rig retargeting failed for '%1': %2")
                                           .arg(relMdlPath, retargetRes.message());
                result.errors.append(errMsg);
                context.error(errMsg);
                continue;
            }
            const auto& report = retargetRes.value();
            for (const QString& w : report.warnings) {
                const QString fullWarn = QStringLiteral("[%1] %2").arg(relMdlPath, w);
                result.warnings.append(fullWarn);
                context.warning(fullWarn);
            }
            if (report.retargeted) {
                context.info(
                    QCoreApplication::translate(
                        "ModelImportWorkflow",
                        "Retargeted character '%1' (%2 mapped bones, %3 constraints, %4 jiggle bones, %5 custom animations).")
                        .arg(relMdlPath)
                        .arg(report.mappedBoneCount)
                        .arg(report.emittedConstraintCount)
                        .arg(report.remappedJiggleBoneCount)
                        .arg(report.retargetedCustomSequenceCount));
            }
        }

        PreparedModel pm;
        pm.relMdlPath = relMdlPath;
        pm.asset = std::move(asset);
        preparedModels.append(std::move(pm));

        context.updateProgress(0.05 + 0.45 * (static_cast<double>(idx + 1) / totalModels));
    }

    if (preparedModels.isEmpty()) {
        context.updateProgress(1.0);
        return Core::Result<ModelImportResult>::success(std::move(result));
    }

    // =========================================================================
    // Stage 5: Resolve materials across all textures & skinFamilies, collect 2UV set
    // =========================================================================
    context.updateCurrentMessage(
        QCoreApplication::translate("ModelImportWorkflow", "Resolving model materials and skin families..."));

    QStringList allMaterialVmtPaths;
    QSet<QString> seenMaterialVmts;
    QSet<QString> forceSecondaryUvMaterials;

    for (auto& pm : preparedModels) {
        if (context.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }

        const auto& asset = pm.asset;
        const int numTextures = static_cast<int>(asset.textures.size());
        QVector<QString> resolvedVmtPerTex(numTextures);
        QVector<QString> resolvedVmatPerTex(numTextures);

        for (int ti = 0; ti < numTextures; ++ti) {
            const QString vmtPath = resolveMaterialVmtPath(
                asset.textures[ti],
                asset.cdMaterials,
                options,
                pool,
                context.token());
            resolvedVmtPerTex[ti] = vmtPath;

            if (!vmtPath.isEmpty()) {
                resolvedVmatPerTex[ti] = AssetPath::replaceExtension(vmtPath, u".vmat");
                if (!options.skipModelMaterials) {
                    if (!seenMaterialVmts.contains(vmtPath)) {
                        seenMaterialVmts.insert(vmtPath);
                        allMaterialVmtPaths.append(vmtPath);
                    }
                    if (asset.hasUv2) {
                        forceSecondaryUvMaterials.insert(vmtPath);
                    }
                }
            } else {
                const QString expectedVmt = defaultCandidateVmtPath(asset.textures[ti], asset.cdMaterials);
                if (!expectedVmt.isEmpty()) {
                    resolvedVmatPerTex[ti] = AssetPath::replaceExtension(expectedVmt, u".vmat");
                }
            }
        }

        const int slotCount = !asset.skinFamilies.isEmpty()
            ? static_cast<int>(asset.skinFamilies[0].size())
            : numTextures;

        QSet<QString> usedFbxMatNames;
        QVector<QString> defaultVmatPerSlot(slotCount);
        pm.fbxMaterialNames.reserve(slotCount);

        for (int slot = 0; slot < slotCount; ++slot) {
            const int texIdx = !asset.skinFamilies.isEmpty()
                ? asset.skinFamilies[0][slot]
                : slot;
            QString baseName = (texIdx >= 0 && texIdx < numTextures)
                ? QFileInfo(asset.textures[texIdx]).completeBaseName()
                : QStringLiteral("mat_%1").arg(slot);
            QString fbxName = sanitizeIdentifier(baseName);
            if (usedFbxMatNames.contains(fbxName.toLower())) {
                fbxName = QStringLiteral("%1_%2").arg(fbxName).arg(slot);
            }
            usedFbxMatNames.insert(fbxName.toLower());
            pm.fbxMaterialNames.append(fbxName);

            const QString targetVmat = (texIdx >= 0 && texIdx < numTextures)
                ? resolvedVmatPerTex[texIdx]
                : QString();
            defaultVmatPerSlot[slot] = targetVmat;

            if (!targetVmat.isEmpty()) {
                VmdlMaterialRemap remap;
                remap.from = fbxName + QStringLiteral(".vmat");
                remap.to = targetVmat;
                pm.defaultMaterialRemaps.append(std::move(remap));
            } else {
                pm.missingMaterials.append(fbxName + QStringLiteral(".vmat"));
            }
        }

        // Additional skin families (1..N-1)
        for (int fam = 1; fam < asset.skinFamilies.size(); ++fam) {
            const auto& famRow = asset.skinFamilies[fam];
            VmdlMaterialGroup grp;
            grp.name = QString::number(fam);
            QSet<QString> seenFromInGroup;

            const int cols = std::min(slotCount, static_cast<int>(famRow.size()));
            for (int slot = 0; slot < cols; ++slot) {
                const int defTex = asset.skinFamilies[0][slot];
                const int famTex = famRow[slot];
                if (famTex == defTex || famTex < 0 || famTex >= numTextures) {
                    continue;
                }
                const QString& fromVmat = defaultVmatPerSlot[slot];
                const QString& toVmat = resolvedVmatPerTex[famTex];
                if (fromVmat.isEmpty() || toVmat.isEmpty() || fromVmat == toVmat) {
                    continue;
                }
                if (!seenFromInGroup.contains(fromVmat)) {
                    seenFromInGroup.insert(fromVmat);
                    grp.remaps.append(VmdlMaterialRemap{fromVmat, toVmat});
                }
            }
            pm.extraMaterialGroups.append(std::move(grp));
        }

        if (options.skipModelMaterials) {
            pm.skipCompile = true;
        }
    }
    context.updateProgress(0.60);

    // =========================================================================
    // Stage 6: Convert model materials via MaterialConvertWorkflow (deferred compile)
    // =========================================================================
    QStringList filesToCompile;

    if (!options.skipModelMaterials && !allMaterialVmtPaths.isEmpty()) {
        context.updateCurrentMessage(
            QCoreApplication::translate("ModelImportWorkflow", "Converting %1 model material(s)...")
                .arg(allMaterialVmtPaths.size()));

        Workflow::Material::MaterialConvertOptions matOpts;
        matOpts.searchTargets = options.searchTargets;
        matOpts.destContentDir = options.destContentDir;
        matOpts.cs2BaseDir = options.cs2BaseDir;
        matOpts.vpkIndex = options.vpkIndex;
        matOpts.cs2Index = options.cs2Index;
        matOpts.archivePool = &pool;
        matOpts.materialRelativePaths = allMaterialVmtPaths;
        matOpts.localSearchRoots = options.localSearchRoots;
        matOpts.extraPackArchives = options.extraPackArchives;
        matOpts.defaultMaterialUsage = Domain::Material::MaterialUsage::Model;
        matOpts.forceSecondaryUvMaterials = forceSecondaryUvMaterials;
        matOpts.overwriteNativeAssets = options.overwriteNativeAssets;
        matOpts.compileResources = false; // Batched in Stage 7
        matOpts.cleanupOnFailure = options.cleanupOnFailure;

        auto matRes = Workflow::Material::MaterialConvertWorkflow::run(matOpts, context);
        if (matRes.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }
        if (matRes.isSuccess()) {
            const auto& mr = matRes.value();
            result.convertedMaterials = mr.convertedMaterials;
            result.skippedNativeMaterials = mr.skippedNative;
            result.warnings.append(mr.warnings);
            result.errors.append(mr.errors);
            for (const QString& genFile : mr.generatedFiles) {
                createdFiles.append(genFile);
                if (genFile.endsWith(QLatin1String(".vmat"), Qt::CaseInsensitive)
                    || genFile.endsWith(QLatin1String(".vtex"), Qt::CaseInsensitive)) {
                    filesToCompile.append(genFile);
                    result.generatedMaterialFiles.append(genFile);
                }
            }
        } else {
            const QString warnMsg = QCoreApplication::translate("ModelImportWorkflow", "Model material conversion reported failure: %1")
                                        .arg(matRes.message());
            result.warnings.append(warnMsg);
            context.warning(warnMsg);
        }
    }
    // Check whether all referenced materials exist in CS2 resources (native VPK or addon content);
    // do NOT substitute fallback materials — skip resourcecompiler compilation for models with missing materials instead.
    if (options.skipModelMaterials) {
        const QString warnMsg = QCoreApplication::translate(
            "ModelImportWorkflow",
            "Model material conversion is skipped; skipping resourcecompiler compilation for exported .vmdl files.");
        result.warnings.append(warnMsg);
        context.warning(warnMsg);
    } else {
        auto vmatAvailable = [&](const QString& vmatRelPath) -> bool {
            if (vmatRelPath.isEmpty()) {
                return false;
            }
            if (options.cs2Index && options.cs2Index->hasCs2NativeAsset(vmatRelPath)) {
                return true;
            }
            const auto diskOpt = options.destContentDir.resolveBelow(vmatRelPath);
            return diskOpt.has_value() && Core::FileSystem::FileSystem::isFile(diskOpt->toString());
        };
        for (auto& pm : preparedModels) {
            QSet<QString> seenMissing;
            auto recordIfMissing = [&](const QString& vmatRelPath) {
                if (!vmatAvailable(vmatRelPath)) {
                    const QString key = vmatRelPath.toLower();
                    if (!seenMissing.contains(key)) {
                        seenMissing.insert(key);
                        pm.missingMaterials.append(vmatRelPath.isEmpty() ? QStringLiteral("<empty>") : vmatRelPath);
                    }
                }
            };

            for (const auto& r : pm.defaultMaterialRemaps) {
                recordIfMissing(r.to);
            }
            for (const auto& grp : pm.extraMaterialGroups) {
                for (const auto& r : grp.remaps) {
                    recordIfMissing(r.to);
                }
            }
            if (!pm.missingMaterials.isEmpty()) {
                pm.skipCompile = true;
                const QString warnMsg = QCoreApplication::translate(
                    "ModelImportWorkflow",
                    "[%1] Material(s) unavailable in CS2 resources (%2); skipping resourcecompiler compilation for this model.")
                                            .arg(pm.relMdlPath, pm.missingMaterials.join(QStringLiteral(", ")));
                result.warnings.append(warnMsg);
                context.warning(warnMsg);
            }
        }
    }
    context.updateProgress(0.75);

    // =========================================================================
    // Stage 7a: Emit FBX & .vmdl files atomically under destContentDir
    // =========================================================================
    const int numPrepared = static_cast<int>(preparedModels.size());
    for (int pi = 0; pi < numPrepared; ++pi) {
        if (context.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }

        const auto& pm = preparedModels[pi];
        const auto& asset = pm.asset;

        context.updateCurrentMessage(
            QCoreApplication::translate("ModelImportWorkflow", "Writing FBX & VMDL (%1/%2): %3")
                .arg(pi + 1)
                .arg(numPrepared)
                .arg(pm.relMdlPath));

        const QString relWithoutExt = AssetPath::replaceExtension(pm.relMdlPath, {});
        const QFileInfo relInfo(relWithoutExt);
        const QString relDir = relInfo.path() == QLatin1String(".") ? QString() : relInfo.path();
        const QString stem = relInfo.fileName();
        const QString refsBaseRel = relDir.isEmpty()
            ? QStringLiteral("%1_refs").arg(stem)
            : QStringLiteral("%1/%2_refs").arg(relDir, stem);

        const bool hasSkeleton = !asset.bones.isEmpty() && (!asset.isStaticProp || asset.bones.size() > 1);
        const bool multipleSubModels = [&]() {
            int count = 0;
            for (const auto& bp : asset.bodyParts) {
                for (const auto& sub : bp.subModels) {
                    if (!sub.isBlank && !sub.lods.isEmpty()) {
                        ++count;
                    }
                }
            }
            return count > 1;
        }();

        VmdlWriteRequest vmdlReq;
        vmdlReq.asset = &asset;
        vmdlReq.config = options.convertConfig;
        vmdlReq.defaultMaterialRemaps = pm.defaultMaterialRemaps;
        vmdlReq.extraMaterialGroups = pm.extraMaterialGroups;

        bool modelWriteFailed = false;
        QSet<QString> usedMeshEntryNames;

        // 7a-1: Render mesh FBX files
        for (int bpIdx = 0; bpIdx < asset.bodyParts.size() && !modelWriteFailed; ++bpIdx) {
            const auto& bp = asset.bodyParts[bpIdx];
            for (int subIdx = 0; subIdx < bp.subModels.size() && !modelWriteFailed; ++subIdx) {
                const auto& sub = bp.subModels[subIdx];
                if (sub.isBlank || sub.lods.isEmpty()) {
                    continue;
                }
                const int lodCount = options.convertConfig.importAllLods
                    ? static_cast<int>(sub.lods.size())
                    : 1;
                for (int li = 0; li < lodCount && li < sub.lods.size() && !modelWriteFailed; ++li) {
                    const auto& lod = sub.lods[li];
                    if (lod.meshes.isEmpty()) {
                        continue;
                    }

                    QString meshEntryName;
                    if (multipleSubModels) {
                        QString bpStem = sanitizeIdentifier(bp.name);
                        if (bpStem.size() > 16) {
                            bpStem = bpStem.left(16);
                        }
                        const QString rawSubBase = QFileInfo(sub.name).completeBaseName();
                        QString subStem = rawSubBase.isEmpty()
                            ? QStringLiteral("bp%1_sm%2").arg(bpIdx).arg(subIdx)
                            : sanitizeIdentifier(rawSubBase);
                        if (subStem.size() > 24) {
                            subStem = subStem.left(24);
                        }
                        meshEntryName = QStringLiteral("%1_%2_lod%3")
                                            .arg(bpStem, subStem)
                                            .arg(lod.lodIndex);
                    } else {
                        QString shortStem = sanitizeIdentifier(stem);
                        if (shortStem.size() > 36) {
                            shortStem = shortStem.left(36);
                        }
                        meshEntryName = QStringLiteral("%1_lod%2")
                                            .arg(shortStem)
                                            .arg(lod.lodIndex);
                    }
                    if (usedMeshEntryNames.contains(meshEntryName.toLower())) {
                        meshEntryName = QStringLiteral("%1_%2_%3").arg(meshEntryName).arg(bpIdx).arg(subIdx);
                    }
                    usedMeshEntryNames.insert(meshEntryName.toLower());

                    const QString fbxRelPath = QStringLiteral("%1/mesh/%2.fbx").arg(refsBaseRel, meshEntryName);
                    const auto fbxAbsOpt = options.destContentDir.resolveBelow(fbxRelPath);
                    if (!fbxAbsOpt.has_value()) {
                        modelWriteFailed = true;
                        const QString errMsg = QCoreApplication::translate("ModelImportWorkflow", "Invalid output path for mesh FBX: %1").arg(fbxRelPath);
                        result.errors.append(errMsg);
                        context.error(errMsg);
                        break;
                    }

                    FbxRenderMeshWriteRequest fbxReq;
                    fbxReq.meshName = meshEntryName;
                    fbxReq.meshes = lod.meshes;
                    fbxReq.materialNames = pm.fbxMaterialNames;
                    fbxReq.bones = asset.bones;
                    fbxReq.includeSkeleton = hasSkeleton;
                    fbxReq.includeBlendShapes = (lod.lodIndex == 0 && options.convertConfig.importAnimations);

                    auto writeRes = ModelFbxWriter::writeRenderMeshFbx(*fbxAbsOpt, fbxReq, options.destContentDir);
                    if (writeRes.isFailure()) {
                        modelWriteFailed = true;
                        const QString errMsg = QCoreApplication::translate("ModelImportWorkflow", "Failed to write mesh FBX '%1': %2")
                                                   .arg(fbxRelPath, writeRes.message());
                        result.errors.append(errMsg);
                        context.error(errMsg);
                        break;
                    }

                    createdFiles.append(fbxAbsOpt->toString());
                    result.generatedFbxFiles.append(fbxAbsOpt->toString());

                    VmdlRenderMeshEntry rmEntry;
                    rmEntry.name = meshEntryName;
                    rmEntry.relativeFbxPath = fbxRelPath;
                    rmEntry.bodyPartIndex = bpIdx;
                    rmEntry.subModelIndex = subIdx;
                    rmEntry.lodIndex = lod.lodIndex;
                    rmEntry.switchThreshold = lod.switchPoint;
                    vmdlReq.renderMeshes.append(std::move(rmEntry));
                }
            }
        }

        if (modelWriteFailed) {
            ++result.failedModels;
            continue;
        }

        // 7a-2: Physics FBX
        if (options.convertConfig.importPhysics && !asset.physics.isEmpty()) {
            bool hasAnyHulls = false;
            for (const auto& s : asset.physics.solids) {
                if (!s.hulls.isEmpty()) {
                    hasAnyHulls = true;
                    break;
                }
            }
            if (hasAnyHulls) {
                const QString physRelPath = QStringLiteral("%1/phys/%2_phys.fbx").arg(refsBaseRel, sanitizeIdentifier(stem));
                const auto physAbsOpt = options.destContentDir.resolveBelow(physRelPath);
                if (physAbsOpt.has_value()) {
                    auto physRes = ModelFbxWriter::writePhysicsFbx(*physAbsOpt, asset.physics, options.destContentDir);
                    if (physRes.isSuccess()) {
                        createdFiles.append(physAbsOpt->toString());
                        result.generatedFbxFiles.append(physAbsOpt->toString());
                        vmdlReq.physicsFbxPath = physRelPath;
                    } else {
                        const QString warnMsg = QCoreApplication::translate("ModelImportWorkflow", "Failed to write physics FBX '%1': %2")
                                                    .arg(physRelPath, physRes.message());
                        result.warnings.append(warnMsg);
                        context.warning(warnMsg);
                    }
                }
            }
        }

        // 7a-3: Animation FBX files (only when sequences remain — cleared in DirectRebind/CharacterRig modes)
        if (options.convertConfig.importAnimations && !asset.sequences.isEmpty() && !asset.bones.isEmpty()) {
            QSet<QString> usedAnimFileNames;
            for (int si = 0; si < asset.sequences.size(); ++si) {
                const auto& seq = asset.sequences[si];
                if (seq.tracks.isEmpty()) {
                    continue;
                }
                QString animStem = sanitizeIdentifier(seq.name);
                if (usedAnimFileNames.contains(animStem.toLower())) {
                    animStem = QStringLiteral("%1_%2").arg(animStem).arg(si);
                }
                usedAnimFileNames.insert(animStem.toLower());

                const QString animRelPath = QStringLiteral("%1/anim/%2.fbx").arg(refsBaseRel, animStem);
                const auto animAbsOpt = options.destContentDir.resolveBelow(animRelPath);
                if (!animAbsOpt.has_value()) {
                    continue;
                }

                auto animRes = ModelFbxWriter::writeAnimationFbx(*animAbsOpt, asset.bones, seq, options.destContentDir);
                if (animRes.isSuccess()) {
                    createdFiles.append(animAbsOpt->toString());
                    result.generatedFbxFiles.append(animAbsOpt->toString());

                    VmdlAnimEntry ae;
                    ae.name = seq.name;
                    ae.relativeFbxPath = animRelPath;
                    ae.sequenceIndex = si;
                    vmdlReq.animations.append(std::move(ae));
                } else {
                    const QString warnMsg = QCoreApplication::translate("ModelImportWorkflow", "Failed to write animation FBX '%1': %2")
                                                .arg(animRelPath, animRes.message());
                    result.warnings.append(warnMsg);
                    context.warning(warnMsg);
                }
            }
        }

        // 7a-4: .vmdl (format:modeldoc41)
        const QString vmdlRelPath = relWithoutExt + QStringLiteral(".vmdl");
        const auto vmdlAbsOpt = options.destContentDir.resolveBelow(vmdlRelPath);
        if (!vmdlAbsOpt.has_value()) {
            ++result.failedModels;
            const QString errMsg = QCoreApplication::translate("ModelImportWorkflow", "Invalid output path for VMDL: %1").arg(vmdlRelPath);
            result.errors.append(errMsg);
            context.error(errMsg);
            continue;
        }

        auto vmdlRes = ModelVmdlWriter::writeVmdl(*vmdlAbsOpt, vmdlReq, options.destContentDir);
        if (vmdlRes.isFailure()) {
            ++result.failedModels;
            const QString errMsg = QCoreApplication::translate("ModelImportWorkflow", "Failed to write VMDL '%1': %2")
                                       .arg(vmdlRelPath, vmdlRes.message());
            result.errors.append(errMsg);
            context.error(errMsg);
            continue;
        }

        createdFiles.append(vmdlAbsOpt->toString());
        result.generatedVmdlFiles.append(vmdlAbsOpt->toString());
        if (!pm.skipCompile) {
            filesToCompile.append(vmdlAbsOpt->toString());
        }
        ++result.convertedModels;

        context.updateProgress(0.75 + 0.15 * (static_cast<double>(pi + 1) / numPrepared));
    }

    // =========================================================================
    // Stage 7b: Single batched ResourceCompilerTool compilation for all .vmat + .vmdl
    // =========================================================================
    if (options.compileResources && !filesToCompile.isEmpty()) {
        if (context.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }

        context.updateCurrentMessage(
            QCoreApplication::translate("ModelImportWorkflow", "Compiling %1 resource(s) via resourcecompiler...")
                .arg(filesToCompile.size()));

        Domain::Tool::ResourceCompilerOptions rcOpts;
        rcOpts.gameDir = Domain::Tool::Cs2PathLayout::gameDirectory(options.cs2BaseDir);
        rcOpts.inputFiles = filesToCompile;
        rcOpts.forceCompile = true;
        rcOpts.verbose = true;
        rcOpts.cancellationToken = context.token();

        const FilesystemPath rcExe = Domain::Tool::Cs2PathLayout::resourceCompilerExecutable(options.cs2BaseDir);
        auto rcRes = Domain::Tool::ResourceCompilerTool::compileResources(rcExe, rcOpts, context.loggingContext());
        if (rcRes.isCancelled()) {
            rollbackIfNeeded();
            return Core::Result<ModelImportResult>::cancelled();
        }
        if (rcRes.isFailure()) {
            if (rcRes.hasValue()) {
                result.compiledCount = rcRes.value().compiledCount;
                result.compiledAssetPaths = rcRes.value().compiledAssetPaths;
                result.errors.append(rcRes.value().compileErrors);
            }
            const QString errMsg = QCoreApplication::translate("ModelImportWorkflow", "Resource compilation failed: %1")
                                       .arg(rcRes.message());
            result.errors.append(errMsg);
            context.error(errMsg);
            rollbackIfNeeded();
            result.compilableFiles = filesToCompile;
            result.allGeneratedFiles = createdFiles;
            return Core::Result<ModelImportResult>::failure(rcRes.error(), errMsg, result);
        }

        const auto& rcVal = rcRes.value();
        result.compiledCount = rcVal.compiledCount;
        result.compiledAssetPaths = rcVal.compiledAssetPaths;
        if (!rcVal.compileErrors.isEmpty()) {
            result.errors.append(rcVal.compileErrors);
        }
    }

    context.updateProgress(1.0);
    result.compilableFiles = filesToCompile;
    result.allGeneratedFiles = createdFiles;

    if (result.convertedModels == 0 && result.skippedNative == 0 && result.failedModels > 0) {
        return Core::Result<ModelImportResult>::failure(
            Core::Error::ErrorCode::OperationFailed,
            QCoreApplication::translate("ModelImportWorkflow", "All %1 requested model(s) failed to import.").arg(result.failedModels),
            result.errors.join(QLatin1Char('\n')),
            result);
    }

    return Core::Result<ModelImportResult>::success(
        std::move(result),
        QCoreApplication::translate(
            "ModelImportWorkflow",
            "Model import completed: %1 converted, %2 skipped native, %3 failed.")
            .arg(result.convertedModels)
            .arg(result.skippedNative)
            .arg(result.failedModels));
}

} // namespace Workflow::Model
