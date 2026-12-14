#include "Workflow/Particle/ParticleImportWorkflow.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QRect>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <optional>
#include <queue>
#include <span>
#include <vector>

#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/AtomicFile.h"
#include "Core/FileSystem/FileSystem.h"
#include "Core/Path/PathUtils.h"
#include "Domain/Asset/AssetLocateStrategy.h"
#include "Domain/Asset/AssetPath.h"
#include "Domain/Game/GameInfoParser.h"
#include "Domain/Game/GameInstallationResolver.h"
#include "Domain/Game/SearchTarget.h"
#include "Domain/Material/TextureIO.h"
#include "Domain/Material/VmtParser.h"
#include "Domain/Material/VtexBuilder.h"
#include "Domain/Material/VtfCodec.h"
#include "Domain/Package/PackArchive.h"
#include "Domain/Package/PackArchivePool.h"
#include "Domain/Package/VpkIndex.h"
#include "Domain/Particle/ParticleTranslator.h"
#include "Domain/Particle/PcfDocument.h"
#include "Domain/Particle/PcfParser.h"
#include "Domain/Particle/VpcfKv3Writer.h"
#include "Domain/Tool/Cs2PathLayout.h"
#include "Domain/Tool/ResourceCompilerTool.h"
#include "Workflow/Model/ModelImportOptions.h"
#include "Workflow/Model/ModelImportWorkflow.h"

namespace Workflow::Particle {

namespace {

using Core::Path::FilesystemPath;
using Domain::Asset::AssetLocateStrategy;
using Domain::Asset::AssetMatchKind;
using Domain::Asset::AssetPath;
using Domain::Game::GameInfoParser;
using Domain::Game::GameInstallationResolver;
using Domain::Game::SearchTarget;
using Domain::Material::TextureIO;
using Domain::Material::VmtMaterial;
using Domain::Material::VmtParser;
using Domain::Material::VtexBuildRequest;
using Domain::Material::VtexBuilder;
using Domain::Material::VtexPreset;
using Domain::Material::VtfCodec;
using Domain::Material::VtfHeaderInfo;
using Domain::Material::VtfSliceSelector;
using Domain::Package::PackArchivePool;
using Domain::Particle::ParticleTranslateInput;
using Domain::Particle::ParticleTranslatePolicy;
using Domain::Particle::ParticleTranslator;
using Domain::Particle::PcfDocument;
using Domain::Particle::PcfParser;
using Domain::Particle::PcfSystemDefinition;
using Domain::Particle::ResolvedParticleMaterial;
using Domain::Particle::VpcfKv3Writer;

constexpr int kMaxCascadeDepth = 16;

QString sanitizeFileStem(const QString& rawName)
{
    QString cleaned = Core::Path::PathUtils::sanitizeFilename(rawName.trimmed(), QStringLiteral("_"));
    cleaned.replace(QLatin1Char(' '), QLatin1Char('_'));
    cleaned = cleaned.toLower();
    if (cleaned.isEmpty()) {
        return QStringLiteral("unnamed");
    }
    return cleaned;
}

bool readDiskFileBytes(const FilesystemPath& path, QByteArray& outBytes)
{
    QFile file(path.toString());
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    outBytes = file.readAll();
    return true;
}

QByteArray bytesFromStdVector(const std::vector<std::byte>& vec)
{
    if (vec.empty()) {
        return {};
    }
    QByteArray out(static_cast<qsizetype>(vec.size()), Qt::Uninitialized);
    std::memcpy(out.data(), vec.data(), vec.size());
    return out;
}

std::span<const std::byte> asByteSpan(const QByteArray& bytes) noexcept
{
    return std::span<const std::byte>(
        reinterpret_cast<const std::byte*>(bytes.constData()),
        static_cast<std::size_t>(bytes.size()));
}

bool hasNonOpaqueAlpha(const QImage& image)
{
    if (image.isNull() || !image.hasAlphaChannel()) {
        return false;
    }
    const QImage rgba = (image.format() == QImage::Format_RGBA8888)
        ? image
        : image.convertToFormat(QImage::Format_RGBA8888);
    const int width = rgba.width();
    const int height = rgba.height();
    for (int y = 0; y < height; ++y) {
        const uchar* scan = rgba.constScanLine(y);
        for (int x = 0; x < width; ++x) {
            if (scan[x * 4 + 3] < 255) {
                return true;
            }
        }
    }
    return false;
}

Core::Result<void> writeUtf8Atomic(
    const FilesystemPath& destPath,
    const QString& text,
    const FilesystemPath& expectedBaseDir)
{
    const Core::Error::ExecutionContext execCtx{
        .stage = QStringLiteral("Writing particle asset file"),
        .targetPath = destPath.toString()
    };
    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<void> {
        Core::FileSystem::AtomicFile::writeAtomic(destPath.toString(), text.toUtf8(), expectedBaseDir);
        return Core::Result<void>::success();
    }, execCtx);
}

QString normalizeSearchRootKey(const FilesystemPath& path)
{
    return QDir::cleanPath(QDir::fromNativeSeparators(path.absolutePath().toString())).toLower();
}

/**
 * @brief Builds Source 1 search targets from s1GameInfoDir / source1GameDir via GameInstallationResolver.
 */
std::vector<SearchTarget> buildSearchTargets(const ParticleImportOptions& options)
{
    std::vector<SearchTarget> targets;
    QSet<QString> seenDirKeys;
    QSet<QString> seenVpkKeys;

    auto addTarget = [&](const SearchTarget& t) {
        if (t.path().isEmpty()) {
            return;
        }
        const QString key = normalizeSearchRootKey(t.path());
        if (t.isVpk()) {
            if (!seenVpkKeys.contains(key)) {
                seenVpkKeys.insert(key);
                targets.push_back(t);
            }
        } else {
            if (!seenDirKeys.contains(key)) {
                seenDirKeys.insert(key);
                targets.push_back(t);
            }
        }
    };

    auto tryInspect = [&](const FilesystemPath& dir) {
        if (dir.isEmpty()) {
            return;
        }
        auto res = GameInstallationResolver::inspectGameInfo(dir);
        if (res.isSuccess()) {
            for (const auto& t : res.value().gameInfo.searchTargets()) {
                addTarget(t);
            }
        } else {
            const FilesystemPath giPath = dir / QStringLiteral("gameinfo.txt");
            if (Core::FileSystem::FileSystem::isFile(giPath.toString())) {
                auto giRes = GameInfoParser::parse(giPath);
                if (giRes.isSuccess()) {
                    for (const auto& t : giRes.value().searchTargets()) {
                        addTarget(t);
                    }
                }
            }
        }
    };

    tryInspect(options.s1GameInfoDir);
    if (targets.empty() && !options.source1GameDir.isEmpty()) {
        tryInspect(options.source1GameDir);
    }

    // Ensure s1GameInfoDir and source1GameDir themselves are present as directory fallbacks
    if (!options.s1GameInfoDir.isEmpty() && Core::FileSystem::FileSystem::isDirectory(options.s1GameInfoDir.toString())) {
        addTarget(SearchTarget::makeDirectory(options.s1GameInfoDir));
    }
    if (!options.source1GameDir.isEmpty() && Core::FileSystem::FileSystem::isDirectory(options.source1GameDir.toString())) {
        addTarget(SearchTarget::makeDirectory(options.source1GameDir));
    }

    return targets;
}

/**
 * @brief Collects localSearchRoots (caller-provided + inferred parent roots of selected .pcf files).
 */
std::vector<FilesystemPath> buildLocalSearchRoots(
    const ParticleImportOptions& options,
    const std::vector<SearchTarget>& searchTargets)
{
    std::vector<FilesystemPath> roots;
    QSet<QString> seenKeys;

    for (const auto& target : searchTargets) {
        if (target.isDirectory() && !target.path().isEmpty()) {
            seenKeys.insert(normalizeSearchRootKey(target.path()));
        }
    }

    auto addRoot = [&](const FilesystemPath& dir) {
        if (dir.isEmpty() || !Core::FileSystem::FileSystem::isDirectory(dir.toString())) {
            return;
        }
        const QString key = normalizeSearchRootKey(dir);
        if (!seenKeys.contains(key)) {
            seenKeys.insert(key);
            roots.push_back(dir);
        }
    };

    for (const auto& r : options.localSearchRoots) {
        addRoot(r);
    }

    // Infer game/mod root for external .pcf files placed inside a .../particles/... subtree
    for (const auto& pcfPath : options.sourcePcfPaths) {
        const QString normalized = QDir::cleanPath(QDir::fromNativeSeparators(pcfPath.absolutePath().toString()));
        const int idx = normalized.lastIndexOf(QStringLiteral("/particles/"), -1, Qt::CaseInsensitive);
        if (idx > 0) {
            addRoot(FilesystemPath(normalized.left(idx)));
        } else {
            const QString parentDir = QFileInfo(normalized).absolutePath();
            if (!parentDir.isEmpty()) {
                addRoot(FilesystemPath(parentDir));
            }
        }
    }

    return roots;
}

/**
 * @brief Computes target relative .vpcf path under particles/.
 *        Preserves subdirectory structure if the source .pcf is inside a particles/ subtree:
 *        particles/<rel_dir>/<pcf_stem>/<sanitized_sys>.vpcf, else particles/<pcf_stem>/<sanitized_sys>.vpcf.
 */
QString computeTargetVpcfRelPath(const QString& sourcePcfPathOrVirtual, const QString& systemName)
{
    QString normSrc = QDir::cleanPath(QDir::fromNativeSeparators(sourcePcfPathOrVirtual));
    const QFileInfo fi(normSrc);
    const QString pcfStem = sanitizeFileStem(fi.completeBaseName());
    const QString sysStem = sanitizeFileStem(systemName);

    QString relSubDir;
    const QString lowerSrc = normSrc.toLower();
    int particlesPos = lowerSrc.lastIndexOf(QStringLiteral("/particles/"));
    int afterParticles = -1;
    if (particlesPos >= 0) {
        afterParticles = particlesPos + static_cast<int>(QStringLiteral("/particles/").size());
    } else if (lowerSrc.startsWith(QStringLiteral("particles/"))) {
        afterParticles = static_cast<int>(QStringLiteral("particles/").size());
    }

    if (afterParticles >= 0) {
        const QString tail = normSrc.mid(afterParticles);
        const int lastSlash = tail.lastIndexOf(QLatin1Char('/'));
        if (lastSlash > 0) {
            const QStringList rawParts = tail.left(lastSlash).split(QLatin1Char('/'), Qt::SkipEmptyParts);
            QStringList safeParts;
            safeParts.reserve(rawParts.size());
            for (const QString& part : rawParts) {
                if (part == QLatin1String(".") || part == QLatin1String("..")) {
                    continue;
                }
                safeParts.append(sanitizeFileStem(part));
            }
            relSubDir = safeParts.join(QLatin1Char('/'));
        }
    }

    const QString rawRel = relSubDir.isEmpty()
        ? QStringLiteral("particles/%1/%2.vpcf").arg(pcfStem, sysStem)
        : QStringLiteral("particles/%1/%2/%3.vpcf").arg(relSubDir, pcfStem, sysStem);

    return AssetPath::normalizeAssetRelativePath(rawRel, u"particles/", u".vpcf");
}

/**
 * @brief Reads a game-relative asset into memory following Source 1 priority order:
 *        localSearchRoots -> extraPackArchives -> AssetLocateStrategy(searchTargets + vpkIndex).
 */
Core::Result<QByteArray> readAssetBytes(
    const QString& rawRelPath,
    const std::vector<FilesystemPath>& localSearchRoots,
    const std::vector<FilesystemPath>& extraPackArchives,
    const std::vector<SearchTarget>& searchTargets,
    PackArchivePool& pool,
    const Domain::Package::VpkIndex* vpkIndex,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<QByteArray>::cancelled();
    }

    const QString relPath = AssetLocateStrategy::normalizeRelativePath(rawRelPath);
    if (relPath.isEmpty()) {
        return Core::Result<QByteArray>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("ParticleImportWorkflow", "Empty asset relative path."));
    }

    for (const auto& root : localSearchRoots) {
        if (token.isCancelled()) {
            return Core::Result<QByteArray>::cancelled();
        }
        const auto candidate = root.resolveBelow(relPath);
        if (candidate.has_value() && Core::FileSystem::FileSystem::isFile(candidate->toString())) {
            QByteArray data;
            if (readDiskFileBytes(*candidate, data)) {
                return Core::Result<QByteArray>::success(std::move(data));
            }
        }
    }

    for (const auto& packPath : extraPackArchives) {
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

    auto locRes = AssetLocateStrategy::locate(relPath, searchTargets, pool, vpkIndex, nullptr, token);
    if (locRes.isCancelled()) {
        return Core::Result<QByteArray>::cancelled();
    }
    if (locRes.isFailure()) {
        return Core::Result<QByteArray>::failure(locRes.error());
    }

    const auto& outcome = locRes.value();
    if (outcome.kind == AssetMatchKind::LooseFile && outcome.location.has_value()) {
        QByteArray data;
        if (readDiskFileBytes(outcome.location->looseFilePath, data)) {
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
        QCoreApplication::translate("ParticleImportWorkflow", "Asset not found: %1").arg(relPath),
        relPath);
}

QStringList collectSystemDependencies(const PcfSystemDefinition& sys)
{
    QStringList deps;
    QSet<QString> seen;
    auto add = [&](const QString& name) {
        const QString trimmed = name.trimmed();
        if (trimmed.isEmpty()) {
            return;
        }
        const QString key = trimmed.toLower();
        if (!seen.contains(key)) {
            seen.insert(key);
            deps.append(trimmed);
        }
    };

    for (const auto& child : sys.children) {
        add(child.childSystemName);
    }
    add(sys.fallbackReplacementDefinition);
    add(sys.lowViolenceDefinition);
    add(sys.cullReplacementDefinition);
    for (const QString& ref : sys.referencedSystems) {
        add(ref);
    }
    return deps;
}

/**
 * @brief Lazily indexes CS2 native particles/<...>/<sys>.vpcf_c paths by system basename.
 */
class Cs2NativeParticleLookup {
public:
    Cs2NativeParticleLookup(const Domain::Package::VpkIndex* cs2Index, PackArchivePool& pool)
        : m_cs2Index(cs2Index)
        , m_pool(pool)
    {
    }

    std::optional<QString> findNativeVpcfPath(
        const QString& systemName,
        const Core::Async::CancellationToken& token)
    {
        if (!m_cs2Index) {
            return std::nullopt;
        }
        ensureIndexed(token);
        if (token.isCancelled()) {
            return std::nullopt;
        }
        const QString key = sanitizeFileStem(systemName);
        if (auto it = m_byBaseName.constFind(key); it != m_byBaseName.constEnd()) {
            return it.value();
        }
        const QString rawLower = systemName.trimmed().toLower();
        if (auto it = m_byBaseName.constFind(rawLower); it != m_byBaseName.constEnd()) {
            return it.value();
        }
        return std::nullopt;
    }

private:
    void ensureIndexed(const Core::Async::CancellationToken& token)
    {
        if (m_indexed || !m_cs2Index) {
            return;
        }
        m_indexed = true;
        for (const auto& vpk : m_cs2Index->vpks()) {
            if (token.isCancelled()) {
                return;
            }
            auto archRes = m_pool.getOrOpen(vpk.path, token);
            if (!archRes.isSuccess() || !archRes.value()) {
                continue;
            }
            auto listRes = archRes.value()->listEntries();
            if (!listRes.isSuccess()) {
                continue;
            }
            for (const QString& rawEntry : listRes.value()) {
                const QString norm = Domain::Package::VpkIndex::normalizePath(rawEntry);
                if (!norm.startsWith(QStringLiteral("particles/"))) {
                    continue;
                }
                QString vpcfRel;
                if (norm.endsWith(QStringLiteral(".vpcf_c"))) {
                    vpcfRel = norm.left(norm.size() - 2);
                } else if (norm.endsWith(QStringLiteral(".vpcf"))) {
                    vpcfRel = norm;
                } else {
                    continue;
                }
                const QString baseName = QFileInfo(vpcfRel).completeBaseName().toLower();
                if (!baseName.isEmpty() && !m_byBaseName.contains(baseName)) {
                    m_byBaseName.insert(baseName, vpcfRel);
                }
            }
        }
    }

    const Domain::Package::VpkIndex* m_cs2Index = nullptr;
    PackArchivePool& m_pool;
    bool m_indexed = false;
    QHash<QString, QString> m_byBaseName;
};

struct Source1PcfCandidate {
    bool isPackEntry = false;
    FilesystemPath fileOrPackPath;
    QString relativePcfPath;
};

/**
 * @brief Lazily discovers and parses Source 1 particles/ .pcf files on demand to satisfy
 *        cross-PCF child/fallback/low-violence/cull-replacement dependencies.
 */
class Source1PcfCatalog {
public:
    Source1PcfCatalog(
        const std::vector<FilesystemPath>& localSearchRoots,
        const std::vector<FilesystemPath>& extraPackArchives,
        const std::vector<SearchTarget>& searchTargets,
        const Domain::Package::VpkIndex* vpkIndex,
        PackArchivePool& pool)
        : m_localSearchRoots(localSearchRoots)
        , m_extraPackArchives(extraPackArchives)
        , m_searchTargets(searchTargets)
        , m_vpkIndex(vpkIndex)
        , m_pool(pool)
    {
    }

    struct FoundSystem {
        PcfSystemDefinition system;
        QString sourcePcfPath;
    };

    std::optional<FoundSystem> findSystem(
        const QString& systemName,
        const Core::Async::CancellationToken& token)
    {
        const QString key = systemName.trimmed().toLower();
        if (key.isEmpty()) {
            return std::nullopt;
        }
        if (auto it = m_cachedSystems.constFind(key); it != m_cachedSystems.constEnd()) {
            return it.value();
        }

        ensureCandidatesDiscovered(token);
        while (m_nextCandidateIndex < m_candidates.size()) {
            if (token.isCancelled()) {
                return std::nullopt;
            }
            const auto& cand = m_candidates[m_nextCandidateIndex++];
            QByteArray bytes;
            if (!cand.isPackEntry) {
                if (!readDiskFileBytes(cand.fileOrPackPath, bytes)) {
                    continue;
                }
            } else {
                auto archRes = m_pool.getOrOpen(cand.fileOrPackPath, token);
                if (!archRes.isSuccess() || !archRes.value()) {
                    continue;
                }
                auto entryRes = archRes.value()->readEntry(cand.relativePcfPath);
                if (!entryRes.isSuccess()) {
                    continue;
                }
                bytes = bytesFromStdVector(entryRes.value());
            }

            auto parseRes = PcfParser::parse(asByteSpan(bytes), cand.relativePcfPath);
            if (!parseRes.isSuccess()) {
                continue;
            }
            for (const auto& sys : parseRes.value().systems) {
                const QString sysKey = sys.name.trimmed().toLower();
                if (!sysKey.isEmpty() && !m_cachedSystems.contains(sysKey)) {
                    m_cachedSystems.insert(sysKey, FoundSystem{sys, cand.relativePcfPath});
                }
            }
            if (auto it = m_cachedSystems.constFind(key); it != m_cachedSystems.constEnd()) {
                return it.value();
            }
        }
        return std::nullopt;
    }

private:
    void ensureCandidatesDiscovered(const Core::Async::CancellationToken& token)
    {
        if (m_discovered) {
            return;
        }
        m_discovered = true;

        QSet<QString> seenRelPcfs;

        auto scanLooseDir = [&](const FilesystemPath& rootDir) {
            const FilesystemPath particlesDir = rootDir / QStringLiteral("particles");
            if (!Core::FileSystem::FileSystem::isDirectory(particlesDir.toString())) {
                return;
            }
            QDirIterator it(
                particlesDir.toString(),
                QStringList{QStringLiteral("*.pcf")},
                QDir::Files,
                QDirIterator::Subdirectories);
            while (it.hasNext()) {
                if (token.isCancelled()) {
                    return;
                }
                const QString filePath = it.next();
                const auto relOpt = AssetPath::fromFilesystemPath(rootDir, FilesystemPath(filePath));
                const QString relPath = relOpt.has_value()
                    ? relOpt->toString().toLower()
                    : (QStringLiteral("particles/") + QFileInfo(filePath).fileName().toLower());
                if (!seenRelPcfs.contains(relPath)) {
                    seenRelPcfs.insert(relPath);
                    m_candidates.push_back(Source1PcfCandidate{false, FilesystemPath(filePath), relPath});
                }
            }
        };

        for (const auto& root : m_localSearchRoots) {
            scanLooseDir(root);
        }
        for (const auto& target : m_searchTargets) {
            if (target.isDirectory()) {
                scanLooseDir(target.path());
            }
        }

        auto scanPack = [&](const FilesystemPath& packPath) {
            if (token.isCancelled()) {
                return;
            }
            auto archRes = m_pool.getOrOpen(packPath, token);
            if (!archRes.isSuccess() || !archRes.value()) {
                return;
            }
            auto listRes = archRes.value()->listEntries();
            if (!listRes.isSuccess()) {
                return;
            }
            for (const QString& rawEntry : listRes.value()) {
                const QString norm = Domain::Package::VpkIndex::normalizePath(rawEntry);
                if (norm.startsWith(QStringLiteral("particles/")) && norm.endsWith(QStringLiteral(".pcf"))) {
                    if (!seenRelPcfs.contains(norm)) {
                        seenRelPcfs.insert(norm);
                        m_candidates.push_back(Source1PcfCandidate{true, packPath, norm});
                    }
                }
            }
        };

        for (const auto& packPath : m_extraPackArchives) {
            scanPack(packPath);
        }
        QSet<QString> scannedVpks;
        if (m_vpkIndex) {
            for (const auto& vpk : m_vpkIndex->vpks()) {
                const QString key = normalizeSearchRootKey(vpk.path);
                if (!scannedVpks.contains(key)) {
                    scannedVpks.insert(key);
                    scanPack(vpk.path);
                }
            }
        }
        for (const auto& target : m_searchTargets) {
            if (target.isVpk()) {
                const QString key = normalizeSearchRootKey(target.path());
                if (!scannedVpks.contains(key)) {
                    scannedVpks.insert(key);
                    scanPack(target.path());
                }
            }
        }
    }

    const std::vector<FilesystemPath>& m_localSearchRoots;
    const std::vector<FilesystemPath>& m_extraPackArchives;
    const std::vector<SearchTarget>& m_searchTargets;
    const Domain::Package::VpkIndex* m_vpkIndex = nullptr;
    PackArchivePool& m_pool;
    bool m_discovered = false;
    std::vector<Source1PcfCandidate> m_candidates;
    std::size_t m_nextCandidateIndex = 0;
    QHash<QString, FoundSystem> m_cachedSystems;
};

std::optional<QRect> parseSubrectCrop(const VmtMaterial& vmt)
{
    const auto pos = vmt.vec2Param(QStringLiteral("$pos"));
    const auto size = vmt.vec2Param(QStringLiteral("$size"));
    if (!pos.has_value() || !size.has_value()) {
        return std::nullopt;
    }
    const int x = static_cast<int>(std::lround((*pos)[0]));
    const int y = static_cast<int>(std::lround((*pos)[1]));
    const int w = static_cast<int>(std::lround((*size)[0]));
    const int h = static_cast<int>(std::lround((*size)[1]));
    if (w <= 0 || h <= 0) {
        return std::nullopt;
    }
    return QRect(x, y, w, h);
}

void registerMaterialVariants(
    QHash<QString, ResolvedParticleMaterial>& map,
    const QString& rawMat,
    const QString& vmtRelPath,
    const ResolvedParticleMaterial& resolved)
{
    auto insertKey = [&](QString key) {
        key = key.trimmed().toLower();
        key.replace(QLatin1Char('\\'), QLatin1Char('/'));
        while (key.startsWith(QLatin1Char('/'))) {
            key.remove(0, 1);
        }
        if (!key.isEmpty()) {
            map.insert(key, resolved);
        }
    };

    insertKey(rawMat);
    insertKey(vmtRelPath);

    QString noPrefix = vmtRelPath;
    if (noPrefix.startsWith(QStringLiteral("materials/"), Qt::CaseInsensitive)) {
        noPrefix = noPrefix.mid(10);
        insertKey(noPrefix);
    }
    if (vmtRelPath.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)) {
        insertKey(vmtRelPath.left(vmtRelPath.size() - 4));
    }
    if (noPrefix.endsWith(QStringLiteral(".vmt"), Qt::CaseInsensitive)) {
        insertKey(noPrefix.left(noPrefix.size() - 4));
    }
}

/**
 * @brief Best-effort removal of half-finished artifacts left behind by a cancelled
 *        or fully failed workflow across both content/csgo_addons and game/csgo_addons.
 */
void cleanupGeneratedArtifacts(
    const QStringList& createdContentFiles,
    const QStringList& compiledGameFiles,
    const FilesystemPath& contentAddonDir,
    const FilesystemPath& gameAddonDir,
    const Common::ImportContext& context)
{
    int removed = 0;
    QSet<QString> removedPaths;

    auto removeIfWithin = [&](const QString& path, const FilesystemPath& expectedBaseDir) {
        const QString key = QDir::cleanPath(path).toLower();
        if (key.isEmpty() || removedPaths.contains(key)) {
            return;
        }
        if (!expectedBaseDir.isEmpty() && !FilesystemPath(path).isSubpathOf(expectedBaseDir)) {
            context.warning(QCoreApplication::translate(
                "ParticleImportWorkflow",
                "Skipping cleanup of artifact outside expected base directory: %1").arg(path));
            return;
        }
        QFile file(path);
        if (file.exists()) {
            if (file.remove()) {
                removedPaths.insert(key);
                ++removed;
            } else {
                context.warning(QCoreApplication::translate(
                    "ParticleImportWorkflow",
                    "Failed to clean up generated artifact: %1 (%2)")
                    .arg(path, file.errorString()));
            }
        }
    };

    for (auto it = compiledGameFiles.crbegin(); it != compiledGameFiles.crend(); ++it) {
        removeIfWithin(*it, gameAddonDir);
    }

    for (auto it = createdContentFiles.crbegin(); it != createdContentFiles.crend(); ++it) {
        const QString& contentPath = *it;
        if (!contentAddonDir.isEmpty() && !gameAddonDir.isEmpty()) {
            const auto relOpt = AssetPath::fromFilesystemPath(contentAddonDir, FilesystemPath(contentPath));
            if (relOpt.has_value()) {
                const auto compiledOpt = gameAddonDir.resolveBelow(relOpt->toString() + QStringLiteral("_c"));
                if (compiledOpt.has_value()) {
                    removeIfWithin(compiledOpt->toString(), gameAddonDir);
                }
            }
        }
        removeIfWithin(contentPath, contentAddonDir);
    }

    if (removed > 0) {
        context.info(QCoreApplication::translate(
            "ParticleImportWorkflow",
            "Cleaned up %1 half-finished artifact(s) after cancelled/failed import").arg(removed));
    }
}

struct ExportSystemEntry {
    PcfSystemDefinition system;
    QString targetVpcfRelPath;
    bool isCascaded = false;
};

} // namespace

Core::Result<ParticleImportWorkflowResult> ParticleImportWorkflow::execute(
    const ParticleImportOptions& options,
    const Common::ImportContext& context)
{
    if (context.isCancelled()) {
        return Core::Result<ParticleImportWorkflowResult>::cancelled(
            QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
    }

    if (options.sourcePcfPaths.empty() && options.pcfRelativePaths.isEmpty()) {
        return Core::Result<ParticleImportWorkflowResult>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("ParticleImportWorkflow", "No source PCF files specified"));
    }

    const QString trimmedAddon = options.addonName.trimmed();
    if (options.cs2BaseDir.isEmpty() || trimmedAddon.isEmpty()) {
        return Core::Result<ParticleImportWorkflowResult>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("ParticleImportWorkflow", "CS2 base directory and addon name are required"));
    }

    const FilesystemPath contentAddonDir =
        options.cs2BaseDir / QStringLiteral("content/csgo_addons") / trimmedAddon;
    const FilesystemPath gameAddonDir =
        options.cs2BaseDir / QStringLiteral("game/csgo_addons") / trimmedAddon;

    const std::vector<SearchTarget> searchTargets = buildSearchTargets(options);
    const std::vector<FilesystemPath> localSearchRoots = buildLocalSearchRoots(options, searchTargets);
    PackArchivePool pool;

    ParticleImportWorkflowResult workflowResult;
    QStringList createdFiles;
    QStringList filesToCompile;
    QSet<QString> seenCompileFiles;

    auto addFileToCompile = [&](const QString& absPath) {
        const QString key = QDir::cleanPath(absPath).toLower();
        if (!key.isEmpty() && !seenCompileFiles.contains(key)) {
            seenCompileFiles.insert(key);
            filesToCompile.append(absPath);
        }
    };

    // =========================================================================
    // Stage 1 (0% -> 20%): Parse Input PCFs & Two-Tier Cross-PCF Closure
    // =========================================================================
    QVector<ExportSystemEntry> systemsToExport;
    QHash<QString, QString> systemVpcfPathMap; // lowercase systemName -> target .vpcf relPath
    QSet<QString> exportedSystemKeys;

    struct InputPcfItem {
        bool isRelative = false;
        FilesystemPath diskPath;
        QString relativePath;
        QString displayLabel;
    };

    QVector<InputPcfItem> inputPcfs;
    inputPcfs.reserve(static_cast<qsizetype>(options.sourcePcfPaths.size()) + options.pcfRelativePaths.size());
    for (const auto& diskPcf : options.sourcePcfPaths) {
        if (!diskPcf.isEmpty()) {
            InputPcfItem item;
            item.isRelative = false;
            item.diskPath = diskPcf;
            item.displayLabel = QFileInfo(diskPcf.toString()).fileName();
            inputPcfs.append(std::move(item));
        }
    }
    QSet<QString> seenRelPcfs;
    for (const QString& rawRel : options.pcfRelativePaths) {
        const QString normRel = AssetPath::normalizeAssetRelativePath(rawRel, u"particles/", u".pcf");
        if (!normRel.isEmpty() && !seenRelPcfs.contains(normRel)) {
            seenRelPcfs.insert(normRel);
            InputPcfItem item;
            item.isRelative = true;
            item.relativePath = normRel;
            item.displayLabel = QFileInfo(normRel).fileName();
            inputPcfs.append(std::move(item));
        }
    }

    if (inputPcfs.isEmpty()) {
        return Core::Result<ParticleImportWorkflowResult>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("ParticleImportWorkflow", "No source PCF files specified"));
    }

    const int totalPcfCount = static_cast<int>(inputPcfs.size());
    for (int i = 0; i < totalPcfCount; ++i) {
        if (context.isCancelled()) {
            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
        }

        const InputPcfItem& pcfItem = inputPcfs[i];
        const QString& pcfFileName = pcfItem.displayLabel;
        const QString sourceId = pcfItem.isRelative ? pcfItem.relativePath : pcfItem.diskPath.toString();
        context.updateCurrentMessage(
            QCoreApplication::translate("ParticleImportWorkflow", "Parsing PCF (%1/%2): %3")
                .arg(i + 1)
                .arg(totalPcfCount)
                .arg(pcfFileName));

        QByteArray pcfBytes;
        if (pcfItem.isRelative) {
            auto readRes = readAssetBytes(
                pcfItem.relativePath,
                localSearchRoots,
                options.extraPackArchives,
                searchTargets,
                pool,
                options.vpkIndex.get(),
                context.token());
            if (readRes.isCancelled()) {
                return Core::Result<ParticleImportWorkflowResult>::cancelled(
                    QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
            }
            if (readRes.isFailure()) {
                const QString warnMsg = QCoreApplication::translate(
                    "ParticleImportWorkflow", "Failed to read PCF asset '%1': %2")
                    .arg(pcfItem.relativePath, readRes.message());
                context.warning(warnMsg);
                workflowResult.warnings.append(warnMsg);
                workflowResult.failedPcfFiles.append(sourceId);
                workflowResult.totalFailed += 1;
                continue;
            }
            pcfBytes = std::move(readRes.value());
        } else if (!readDiskFileBytes(pcfItem.diskPath, pcfBytes)) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow", "Failed to read PCF file: %1").arg(pcfItem.diskPath.toString());
            context.warning(warnMsg);
            workflowResult.warnings.append(warnMsg);
            workflowResult.failedPcfFiles.append(sourceId);
            workflowResult.totalFailed += 1;
            continue;
        }

        auto parseRes = PcfParser::parse(asByteSpan(pcfBytes), sourceId);
        if (parseRes.isFailure()) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow", "Failed to parse PCF '%1': %2")
                .arg(pcfFileName, parseRes.message());
            context.warning(warnMsg);
            workflowResult.warnings.append(warnMsg);
            workflowResult.failedPcfFiles.append(sourceId);
            workflowResult.totalFailed += 1;
            continue;
        }

        const PcfDocument& doc = parseRes.value();
        for (const QString& w : doc.warnings) {
            const QString fullWarn = QStringLiteral("[%1] %2").arg(pcfFileName, w);
            workflowResult.warnings.append(fullWarn);
            context.warning(fullWarn);
        }

        if (doc.systems.isEmpty()) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow", "PCF '%1' contains no particle systems").arg(pcfFileName);
            context.warning(warnMsg);
            workflowResult.warnings.append(warnMsg);
            workflowResult.failedPcfFiles.append(sourceId);
            workflowResult.totalFailed += 1;
            continue;
        }

        for (const auto& sys : doc.systems) {
            const QString sysKey = sys.name.trimmed().toLower();
            if (sysKey.isEmpty() || exportedSystemKeys.contains(sysKey)) {
                continue;
            }
            const QString targetVpcf = computeTargetVpcfRelPath(sourceId, sys.name);
            if (targetVpcf.isEmpty()) {
                continue;
            }
            exportedSystemKeys.insert(sysKey);
            systemVpcfPathMap.insert(sysKey, targetVpcf);
            systemsToExport.append(ExportSystemEntry{sys, targetVpcf, false});
        }

        context.updateProgress(0.10 * (static_cast<double>(i + 1) / totalPcfCount));
    }

    if (systemsToExport.isEmpty()) {
        return Core::Result<ParticleImportWorkflowResult>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("ParticleImportWorkflow", "No particle systems could be parsed from the selected PCF files"));
    }

    // Two-tier cross-PCF dependency closure (BFS with cycle guard & max depth 16)
    context.updateCurrentMessage(
        QCoreApplication::translate("ParticleImportWorkflow", "Resolving cross-PCF particle dependencies..."));

    Cs2NativeParticleLookup cs2ParticleLookup(options.cs2Index.get(), pool);
    Source1PcfCatalog s1PcfCatalog(localSearchRoots, options.extraPackArchives, searchTargets, options.vpkIndex.get(), pool);

    struct DepQueueItem {
        QString systemName;
        int depth = 0;
    };
    std::queue<DepQueueItem> depQueue;
    QSet<QString> visitedDeps;

    for (const auto& entry : systemsToExport) {
        visitedDeps.insert(entry.system.name.trimmed().toLower());
        for (const QString& dep : collectSystemDependencies(entry.system)) {
            const QString depKey = dep.toLower();
            if (!systemVpcfPathMap.contains(depKey) && !visitedDeps.contains(depKey)) {
                depQueue.push(DepQueueItem{dep, 1});
            }
        }
    }

    while (!depQueue.empty()) {
        if (context.isCancelled()) {
            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
        }

        const DepQueueItem item = depQueue.front();
        depQueue.pop();

        const QString depKey = item.systemName.trimmed().toLower();
        if (depKey.isEmpty() || systemVpcfPathMap.contains(depKey) || visitedDeps.contains(depKey)) {
            continue;
        }
        visitedDeps.insert(depKey);

        if (item.depth > kMaxCascadeDepth) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow",
                "Cross-PCF dependency depth limit (%1) reached for particle system '%2'")
                .arg(kMaxCascadeDepth)
                .arg(item.systemName);
            workflowResult.warnings.append(warnMsg);
            context.warning(warnMsg);
            continue;
        }

        // Tier 1: CS2 native .vpcf_c reuse
        if (auto nativeVpcf = cs2ParticleLookup.findNativeVpcfPath(item.systemName, context.token()); nativeVpcf.has_value()) {
            systemVpcfPathMap.insert(depKey, *nativeVpcf);
            continue;
        }
        if (context.isCancelled()) {
            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
        }

        // Tier 2: On-demand Source 1 PCF scan & cascade export
        if (auto found = s1PcfCatalog.findSystem(item.systemName, context.token()); found.has_value()) {
            const QString targetVpcf = computeTargetVpcfRelPath(found->sourcePcfPath, found->system.name);
            if (!targetVpcf.isEmpty()) {
                exportedSystemKeys.insert(depKey);
                systemVpcfPathMap.insert(depKey, targetVpcf);
                systemsToExport.append(ExportSystemEntry{found->system, targetVpcf, true});
                workflowResult.totalCascadedSystems += 1;

                for (const QString& nestedDep : collectSystemDependencies(found->system)) {
                    const QString nestedKey = nestedDep.toLower();
                    if (!systemVpcfPathMap.contains(nestedKey) && !visitedDeps.contains(nestedKey)) {
                        depQueue.push(DepQueueItem{nestedDep, item.depth + 1});
                    }
                }
            }
        } else if (!context.isCancelled()) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow",
                "Referenced particle system '%1' was not found in batch, CS2 native assets, or Source 1 PCFs")
                .arg(item.systemName);
            workflowResult.warnings.append(warnMsg);
            context.warning(warnMsg);
        }
    }
    context.updateProgress(0.20);

    // =========================================================================
    // Stage 2 (20% -> 45%): Material Resolution & Dependency Texture Export
    // =========================================================================
    QStringList uniqueMaterials;
    QSet<QString> seenMatKeys;
    auto collectMaterial = [&](const QString& rawMat) {
        const QString trimmed = rawMat.trimmed();
        if (trimmed.isEmpty()) {
            return;
        }
        const QString normVmt = AssetPath::normalizeAssetRelativePath(trimmed, u"materials/", u".vmt");
        const QString key = normVmt.isEmpty() ? trimmed.toLower() : normVmt;
        if (!seenMatKeys.contains(key)) {
            seenMatKeys.insert(key);
            uniqueMaterials.append(trimmed);
        }
    };

    for (const auto& entry : systemsToExport) {
        collectMaterial(entry.system.material);
        for (const QString& m : entry.system.referencedMaterials) {
            collectMaterial(m);
        }
    }

    QHash<QString, ResolvedParticleMaterial> resolvedMaterials;
    QHash<QString, bool> handledVtexKeys; // vtexRelPath -> succeeded

    const Domain::Material::VmtIncludeResolver vmtIncludeResolver =
        [&](const QString& includeRelPath) -> Core::Result<QByteArray> {
            return readAssetBytes(
                includeRelPath,
                localSearchRoots,
                options.extraPackArchives,
                searchTargets,
                pool,
                options.vpkIndex.get(),
                context.token());
        };

    auto exportTextureVtex = [&](
        const QString& rawTexPath,
        const QString& targetVtexRelPath,
        bool isNormalMap,
        const std::optional<QRect>& subrectCrop) -> Core::Result<void>
    {
        if (context.isCancelled()) {
            return Core::Result<void>::cancelled();
        }
        if (targetVtexRelPath.isEmpty()) {
            return Core::Result<void>::failure(
                Core::Error::ErrorCode::InvalidPath,
                QCoreApplication::translate("ParticleImportWorkflow", "Empty target .vtex path"));
        }

        if (auto it = handledVtexKeys.constFind(targetVtexRelPath); it != handledVtexKeys.constEnd()) {
            return it.value()
                ? Core::Result<void>::success()
                : Core::Result<void>::failure(Core::Error::ErrorCode::OperationFailed, QString());
        }

        // CS2 native priority: skip export if native CS2 .vtex_c already exists
        if (options.cs2Index && options.cs2Index->hasCs2NativeAsset(targetVtexRelPath)) {
            handledVtexKeys.insert(targetVtexRelPath, true);
            workflowResult.totalTexturesReusedCs2 += 1;
            return Core::Result<void>::success();
        }

        const QString vtfRelPath = AssetPath::normalizeAssetRelativePath(rawTexPath, u"materials/", u".vtf");
        auto vtfRes = readAssetBytes(
            vtfRelPath,
            localSearchRoots,
            options.extraPackArchives,
            searchTargets,
            pool,
            options.vpkIndex.get(),
            context.token());
        if (vtfRes.isCancelled()) {
            return Core::Result<void>::cancelled();
        }
        if (vtfRes.isFailure()) {
            handledVtexKeys.insert(targetVtexRelPath, false);
            return Core::Result<void>::failure(vtfRes.error());
        }

        const QByteArray& vtfBytes = vtfRes.value();
        const auto vtfSpan = asByteSpan(vtfBytes);
        auto headerRes = VtfCodec::readHeaderFromMemory(vtfSpan, vtfRelPath);
        if (headerRes.isFailure()) {
            handledVtexKeys.insert(targetVtexRelPath, false);
            return Core::Result<void>::failure(headerRes.error());
        }

        const VtfHeaderInfo header = headerRes.value();
        const QString stemRelPath = AssetPath::replaceExtension(targetVtexRelPath, {});
        const QString stemFileName = QFileInfo(stemRelPath).fileName();

        QString vtexInputRelPath;
        bool hasAlpha = header.hasAlphaChannel;
        bool handled = false;

        // Subrect crop -> single cropped PNG
        if (subrectCrop.has_value()) {
            auto sliceRes = VtfCodec::readSlice(vtfSpan, {}, vtfRelPath);
            if (sliceRes.isFailure()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(sliceRes.error());
            }
            const QImage& fullImg = sliceRes.value();
            const QRect clamped = QRect(0, 0, fullImg.width(), fullImg.height()).intersected(*subrectCrop);
            const QImage outImg = clamped.isValid() ? fullImg.copy(clamped) : fullImg;
            hasAlpha = hasNonOpaqueAlpha(outImg);

            const QString pngRel = stemRelPath + QStringLiteral(".png");
            const auto pngAbsOpt = contentAddonDir.resolveBelow(pngRel);
            if (!pngAbsOpt.has_value()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(
                    Core::Error::ErrorCode::InvalidPath,
                    QCoreApplication::translate("ParticleImportWorkflow", "Invalid texture output path: %1").arg(pngRel));
            }
            auto writeRes = TextureIO::writeImage(*pngAbsOpt, outImg, contentAddonDir);
            if (writeRes.isFailure()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(writeRes.error());
            }
            createdFiles.append(pngAbsOpt->toString());
            vtexInputRelPath = pngRel;
            handled = true;
        }

        // VTF_RSRC_SHEET sprite atlas -> PNG + .mks
        if (!handled && !isNormalMap && header.hasSheetResource) {
            auto sheetRes = VtfCodec::readSheetFromMemory(vtfSpan, vtfRelPath);
            if (sheetRes.isSuccess() && sheetRes.value().has_value() && !sheetRes.value()->sequences.empty()) {
                auto sliceRes = VtfCodec::readSlice(vtfSpan, {}, vtfRelPath);
                if (sliceRes.isFailure()) {
                    handledVtexKeys.insert(targetVtexRelPath, false);
                    return Core::Result<void>::failure(sliceRes.error());
                }
                const QImage& sheetImg = sliceRes.value();
                hasAlpha = hasNonOpaqueAlpha(sheetImg);

                const QString pngRel = stemRelPath + QStringLiteral(".png");
                const auto pngAbsOpt = contentAddonDir.resolveBelow(pngRel);
                const QString mksRel = stemRelPath + QStringLiteral(".mks");
                const auto mksAbsOpt = contentAddonDir.resolveBelow(mksRel);
                if (!pngAbsOpt.has_value() || !mksAbsOpt.has_value()) {
                    handledVtexKeys.insert(targetVtexRelPath, false);
                    return Core::Result<void>::failure(
                        Core::Error::ErrorCode::InvalidPath,
                        QCoreApplication::translate("ParticleImportWorkflow", "Invalid sheet output path: %1").arg(mksRel));
                }

                auto pngWriteRes = TextureIO::writeImage(*pngAbsOpt, sheetImg, contentAddonDir);
                if (pngWriteRes.isFailure()) {
                    handledVtexKeys.insert(targetVtexRelPath, false);
                    return Core::Result<void>::failure(pngWriteRes.error());
                }
                createdFiles.append(pngAbsOpt->toString());

                auto mksRes = VtexBuilder::buildSheetMks(
                    stemFileName + QStringLiteral(".png"),
                    sheetImg.width(),
                    sheetImg.height(),
                    *sheetRes.value());
                if (mksRes.isFailure()) {
                    handledVtexKeys.insert(targetVtexRelPath, false);
                    return Core::Result<void>::failure(mksRes.error());
                }

                auto mksWriteRes = writeUtf8Atomic(*mksAbsOpt, mksRes.value(), contentAddonDir);
                if (mksWriteRes.isFailure()) {
                    handledVtexKeys.insert(targetVtexRelPath, false);
                    return Core::Result<void>::failure(mksWriteRes.error());
                }
                createdFiles.append(mksAbsOpt->toString());
                vtexInputRelPath = mksRel;
                handled = true;
            }
        }

        // Multi-frame VTF -> per-frame PNGs + .mks
        if (!handled && !isNormalMap && header.frameCount > 1) {
            QStringList frameFileNames;
            frameFileNames.reserve(header.frameCount);
            hasAlpha = false;

            for (std::uint16_t f = 0; f < header.frameCount; ++f) {
                if (context.isCancelled()) {
                    return Core::Result<void>::cancelled();
                }
                VtfSliceSelector sel;
                sel.frame = f;
                auto frameRes = VtfCodec::readSlice(vtfSpan, sel, vtfRelPath);
                if (frameRes.isFailure()) {
                    handledVtexKeys.insert(targetVtexRelPath, false);
                    return Core::Result<void>::failure(frameRes.error());
                }
                const QImage& frameImg = frameRes.value();
                if (!hasAlpha && hasNonOpaqueAlpha(frameImg)) {
                    hasAlpha = true;
                }

                const QString frameSuffix = QStringLiteral("_%1.png").arg(f, 3, 10, QLatin1Char('0'));
                const QString frameRel = stemRelPath + frameSuffix;
                const auto frameAbsOpt = contentAddonDir.resolveBelow(frameRel);
                if (!frameAbsOpt.has_value()) {
                    handledVtexKeys.insert(targetVtexRelPath, false);
                    return Core::Result<void>::failure(
                        Core::Error::ErrorCode::InvalidPath,
                        QCoreApplication::translate("ParticleImportWorkflow", "Invalid frame output path: %1").arg(frameRel));
                }
                auto writeRes = TextureIO::writeImage(*frameAbsOpt, frameImg, contentAddonDir);
                if (writeRes.isFailure()) {
                    handledVtexKeys.insert(targetVtexRelPath, false);
                    return Core::Result<void>::failure(writeRes.error());
                }
                createdFiles.append(frameAbsOpt->toString());
                frameFileNames.append(stemFileName + frameSuffix);
            }

            auto mksRes = VtexBuilder::buildMultiFrameMks(frameFileNames, true);
            if (mksRes.isFailure()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(mksRes.error());
            }

            const QString mksRel = stemRelPath + QStringLiteral(".mks");
            const auto mksAbsOpt = contentAddonDir.resolveBelow(mksRel);
            if (!mksAbsOpt.has_value()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(
                    Core::Error::ErrorCode::InvalidPath,
                    QCoreApplication::translate("ParticleImportWorkflow", "Invalid MKS output path: %1").arg(mksRel));
            }
            auto mksWriteRes = writeUtf8Atomic(*mksAbsOpt, mksRes.value(), contentAddonDir);
            if (mksWriteRes.isFailure()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(mksWriteRes.error());
            }
            createdFiles.append(mksAbsOpt->toString());
            vtexInputRelPath = mksRel;
            handled = true;
        }

        // Single-frame VTF -> single PNG
        if (!handled) {
            auto sliceRes = VtfCodec::readSlice(vtfSpan, {}, vtfRelPath);
            if (sliceRes.isFailure()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(sliceRes.error());
            }
            const QImage& img = sliceRes.value();
            hasAlpha = hasNonOpaqueAlpha(img);

            const QString pngRel = stemRelPath + QStringLiteral(".png");
            const auto pngAbsOpt = contentAddonDir.resolveBelow(pngRel);
            if (!pngAbsOpt.has_value()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(
                    Core::Error::ErrorCode::InvalidPath,
                    QCoreApplication::translate("ParticleImportWorkflow", "Invalid texture output path: %1").arg(pngRel));
            }
            auto writeRes = TextureIO::writeImage(*pngAbsOpt, img, contentAddonDir);
            if (writeRes.isFailure()) {
                handledVtexKeys.insert(targetVtexRelPath, false);
                return Core::Result<void>::failure(writeRes.error());
            }
            createdFiles.append(pngAbsOpt->toString());
            vtexInputRelPath = pngRel;
        }

        // Build & write .vtex descriptor (preserving CLAMP_S/T, NOMIP, NOLOD via sourceVtfHeader)
        VtexBuildRequest vtexReq;
        vtexReq.preset = isNormalMap
            ? VtexPreset::NormalMap2D
            : (hasAlpha ? VtexPreset::Sprite2DAlpha : VtexPreset::Sprite2DOpaque);
        vtexReq.inputRelativePath = vtexInputRelPath;
        vtexReq.sourceVtfHeader = header;

        auto vtexRes = VtexBuilder::buildVtex(vtexReq);
        if (vtexRes.isFailure()) {
            handledVtexKeys.insert(targetVtexRelPath, false);
            return Core::Result<void>::failure(vtexRes.error());
        }

        const auto vtexAbsOpt = contentAddonDir.resolveBelow(targetVtexRelPath);
        if (!vtexAbsOpt.has_value()) {
            handledVtexKeys.insert(targetVtexRelPath, false);
            return Core::Result<void>::failure(
                Core::Error::ErrorCode::InvalidPath,
                QCoreApplication::translate("ParticleImportWorkflow", "Invalid .vtex output path: %1").arg(targetVtexRelPath));
        }

        auto vtexWriteRes = writeUtf8Atomic(*vtexAbsOpt, vtexRes.value(), contentAddonDir);
        if (vtexWriteRes.isFailure()) {
            handledVtexKeys.insert(targetVtexRelPath, false);
            return Core::Result<void>::failure(vtexWriteRes.error());
        }

        const QString vtexAbsStr = vtexAbsOpt->toString();
        createdFiles.append(vtexAbsStr);
        workflowResult.generatedVtexFiles.append(vtexAbsStr);
        addFileToCompile(vtexAbsStr);
        workflowResult.totalTexturesExported += 1;
        handledVtexKeys.insert(targetVtexRelPath, true);
        return Core::Result<void>::success();
    };

    const int totalMaterials = static_cast<int>(uniqueMaterials.size());
    for (int mi = 0; mi < totalMaterials; ++mi) {
        if (context.isCancelled()) {
            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
        }

        const QString& rawMat = uniqueMaterials[mi];
        const QString vmtRelPath = AssetPath::normalizeAssetRelativePath(rawMat, u"materials/", u".vmt");
        if (vmtRelPath.isEmpty()) {
            continue;
        }

        context.updateCurrentMessage(
            QCoreApplication::translate("ParticleImportWorkflow", "Resolving particle material (%1/%2): %3")
                .arg(mi + 1)
                .arg(totalMaterials)
                .arg(vmtRelPath));

        ResolvedParticleMaterial rm;
        rm.sourceVmtRelPath = vmtRelPath;

        auto vmtBytesRes = readAssetBytes(
            vmtRelPath,
            localSearchRoots,
            options.extraPackArchives,
            searchTargets,
            pool,
            options.vpkIndex.get(),
            context.token());
        if (vmtBytesRes.isCancelled()) {
            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
        }

        if (vmtBytesRes.isSuccess()) {
            auto parseVmtRes = VmtParser::parse(vmtBytesRes.value(), vmtRelPath, vmtIncludeResolver);
            if (parseVmtRes.isSuccess()) {
                const VmtMaterial& vmt = parseVmtRes.value();
                rm.found = true;
                rm.shaderLower = vmt.normalizedShaderName.toLower();
                rm.parsedVmt = vmt;

                if (rm.shaderLower == QLatin1String("refract")) {
                    QString normalTex = vmt.normalizedTexturePath(QStringLiteral("$normalmap"));
                    if (normalTex.isEmpty()) {
                        normalTex = vmt.normalizedTexturePath(QStringLiteral("$dudvmap"));
                    }
                    rm.isNormalMap = true;
                    if (!normalTex.isEmpty()) {
                        rm.resolvedVtexRelPath = AssetPath::normalizeAssetRelativePath(normalTex, u"materials/", u".vtex");
                        auto expRes = exportTextureVtex(normalTex, rm.resolvedVtexRelPath, true, std::nullopt);
                        if (expRes.isCancelled()) {
                            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
                            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
                        }
                        if (expRes.isFailure()) {
                            const QString warnMsg = QCoreApplication::translate(
                                "ParticleImportWorkflow",
                                "Failed to export normal map '%1' for material '%2': %3")
                                .arg(normalTex, vmtRelPath, expRes.message());
                            workflowResult.warnings.append(warnMsg);
                            context.warning(warnMsg);
                        }
                    }
                } else if (rm.shaderLower == QLatin1String("subrect")) {
                    QString srcMat = vmt.normalizedTexturePath(QStringLiteral("$material"));
                    const auto cropRect = parseSubrectCrop(vmt);
                    rm.resolvedVtexRelPath = AssetPath::replaceExtension(vmtRelPath, u".vtex");
                    if (!srcMat.isEmpty()) {
                        // $Material in Subrect typically points directly to a VTF texture;
                        // if not found as VTF, try resolving it as a VMT and reading its $basetexture.
                        auto expRes = exportTextureVtex(srcMat, rm.resolvedVtexRelPath, false, cropRect);
                        if (expRes.isCancelled()) {
                            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
                            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
                        }
                        if (expRes.isFailure()) {
                            const QString innerVmtRel = AssetPath::normalizeAssetRelativePath(srcMat, u"materials/", u".vmt");
                            auto innerBytes = readAssetBytes(
                                innerVmtRel,
                                localSearchRoots,
                                options.extraPackArchives,
                                searchTargets,
                                pool,
                                options.vpkIndex.get(),
                                context.token());
                            if (innerBytes.isSuccess()) {
                                auto innerParsed = VmtParser::parse(innerBytes.value(), innerVmtRel, vmtIncludeResolver);
                                if (innerParsed.isSuccess()) {
                                    const QString innerBase = innerParsed.value().normalizedTexturePath(QStringLiteral("$basetexture"));
                                    if (!innerBase.isEmpty()) {
                                        handledVtexKeys.remove(rm.resolvedVtexRelPath);
                                        expRes = exportTextureVtex(innerBase, rm.resolvedVtexRelPath, false, cropRect);
                                    }
                                }
                            }
                        }
                        if (expRes.isCancelled()) {
                            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
                            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
                        }
                        if (expRes.isFailure()) {
                            const QString warnMsg = QCoreApplication::translate(
                                "ParticleImportWorkflow",
                                "Failed to export Subrect texture '%1' for material '%2': %3")
                                .arg(srcMat, vmtRelPath, expRes.message());
                            workflowResult.warnings.append(warnMsg);
                            context.warning(warnMsg);
                        }
                    }
                } else {
                    const QString baseTex = vmt.normalizedTexturePath(QStringLiteral("$basetexture"));
                    if (!baseTex.isEmpty()) {
                        rm.resolvedVtexRelPath = AssetPath::normalizeAssetRelativePath(baseTex, u"materials/", u".vtex");
                        auto expRes = exportTextureVtex(baseTex, rm.resolvedVtexRelPath, false, std::nullopt);
                        if (expRes.isCancelled()) {
                            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
                            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
                        }
                        if (expRes.isFailure()) {
                            const QString warnMsg = QCoreApplication::translate(
                                "ParticleImportWorkflow",
                                "Failed to export base texture '%1' for material '%2': %3")
                                .arg(baseTex, vmtRelPath, expRes.message());
                            workflowResult.warnings.append(warnMsg);
                            context.warning(warnMsg);
                        }
                    }

                    const QString baseTex2 = vmt.normalizedTexturePath(QStringLiteral("$basetexture2"));
                    if (!baseTex2.isEmpty()) {
                        rm.resolvedVtex2RelPath = AssetPath::normalizeAssetRelativePath(baseTex2, u"materials/", u".vtex");
                        auto exp2Res = exportTextureVtex(baseTex2, rm.resolvedVtex2RelPath, false, std::nullopt);
                        if (exp2Res.isCancelled()) {
                            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
                            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
                        }
                        if (exp2Res.isFailure()) {
                            const QString warnMsg = QCoreApplication::translate(
                                "ParticleImportWorkflow",
                                "Failed to export secondary texture '%1' for material '%2': %3")
                                .arg(baseTex2, vmtRelPath, exp2Res.message());
                            workflowResult.warnings.append(warnMsg);
                            context.warning(warnMsg);
                        }
                    }
                }
            } else {
                const QString warnMsg = QCoreApplication::translate(
                    "ParticleImportWorkflow", "Failed to parse VMT '%1': %2")
                    .arg(vmtRelPath, parseVmtRes.message());
                workflowResult.warnings.append(warnMsg);
                context.warning(warnMsg);
            }
        } else {
            // Fallback: check if a CS2 native .vtex_c already exists at the material's stem path
            const QString fallbackVtex = AssetPath::replaceExtension(vmtRelPath, u".vtex");
            if (options.cs2Index && options.cs2Index->hasCs2NativeAsset(fallbackVtex)) {
                rm.found = true;
                rm.resolvedVtexRelPath = fallbackVtex;
                workflowResult.totalTexturesReusedCs2 += 1;
            } else {
                const QString warnMsg = QCoreApplication::translate(
                    "ParticleImportWorkflow", "Particle material VMT not found: %1").arg(vmtRelPath);
                workflowResult.warnings.append(warnMsg);
                context.warning(warnMsg);
            }
        }

        registerMaterialVariants(resolvedMaterials, rawMat, vmtRelPath, rm);
        context.updateProgress(0.20 + 0.25 * (static_cast<double>(mi + 1) / totalMaterials));
    }
    context.updateProgress(0.45);

    // =========================================================================
    // Stage 3 (45% -> 60%): Automatic Particle Model Import (Reuse ModelImportWorkflow)
    // =========================================================================
    QSet<QString> availableModels;
    QStringList modelsToImport;
    QSet<QString> seenModels;

    for (const auto& entry : systemsToExport) {
        for (const QString& rawModel : entry.system.referencedModels) {
            const QString relVmdlPath = ParticleTranslator::normalizeModelVmdlPath(rawModel);
            if (relVmdlPath.isEmpty()) {
                continue;
            }
            const QString relMdlPath = AssetPath::replaceExtension(relVmdlPath, u".mdl");
            if (relMdlPath.isEmpty() || seenModels.contains(relMdlPath)) {
                continue;
            }
            seenModels.insert(relMdlPath);

            if (options.cs2Index && options.cs2Index->hasCs2NativeAsset(relMdlPath)) {
                workflowResult.totalModelsReusedCs2 += 1;
                availableModels.insert(relVmdlPath);
            } else if (const auto existingVmdl = contentAddonDir.resolveBelow(relVmdlPath);
                       existingVmdl.has_value() && Core::FileSystem::FileSystem::isFile(existingVmdl->toString())) {
                availableModels.insert(relVmdlPath);
            } else {
                modelsToImport.append(relMdlPath);
            }
        }
    }

    if (!modelsToImport.isEmpty()) {
        if (context.isCancelled()) {
            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
        }

        context.updateCurrentMessage(
            QCoreApplication::translate("ParticleImportWorkflow", "Importing %1 particle model dependency(ies)...")
                .arg(modelsToImport.size()));

        Workflow::Model::ModelImportOptions modelOpts;
        modelOpts.searchTargets = searchTargets;
        modelOpts.destContentDir = contentAddonDir;
        modelOpts.cs2BaseDir = options.cs2BaseDir;
        modelOpts.vpkIndex = options.vpkIndex;
        modelOpts.cs2Index = options.cs2Index;
        modelOpts.archivePool = &pool;
        modelOpts.modelRelativePaths = modelsToImport;
        modelOpts.localSearchRoots = localSearchRoots;
        modelOpts.extraPackArchives = options.extraPackArchives;
        modelOpts.convertConfig.characterRigMode = Domain::Model::CharacterRigMode::Off;
        modelOpts.convertConfig.importPhysics = true;
        modelOpts.convertConfig.importAnimations = true;
        modelOpts.convertConfig.preserveAllBones = true;
        modelOpts.overwriteNativeAssets = false;
        modelOpts.skipModelMaterials = false;
        modelOpts.compileResources = false;
        modelOpts.cleanupOnFailure = true;

        auto modelRes = Workflow::Model::ModelImportWorkflow::run(modelOpts, context);
        if (modelRes.isCancelled()) {
            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
        }

        const auto mr = modelRes.valueOr(Workflow::Model::ModelImportResult{});
        for (const QString& genFile : mr.allGeneratedFiles) {
            createdFiles.append(genFile);
        }
        for (const QString& compFile : mr.compilableFiles) {
            addFileToCompile(compFile);
        }
        for (const QString& vmdlFile : mr.generatedVmdlFiles) {
            workflowResult.generatedVmdlFiles.append(vmdlFile);
            if (const auto relOpt = AssetPath::fromFilesystemPath(contentAddonDir, FilesystemPath(vmdlFile)); relOpt.has_value()) {
                availableModels.insert(relOpt->toString().toLower());
            }
        }
        workflowResult.totalModelsConverted += mr.convertedModels;
        workflowResult.totalModelsReusedCs2 += mr.skippedNative;

        for (const QString& w : mr.warnings) {
            workflowResult.warnings.append(w);
            context.warning(w);
        }
        for (const QString& e : mr.errors) {
            workflowResult.warnings.append(e);
            context.warning(e);
        }
        if (modelRes.isFailure() && mr.errors.isEmpty() && !modelRes.message().isEmpty()) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow", "Particle model import warning: %1").arg(modelRes.message());
            workflowResult.warnings.append(warnMsg);
            context.warning(warnMsg);
        }
    }
    context.updateProgress(0.60);

    // =========================================================================
    // Stage 4 (60% -> 75%): Translate & Atomically Write .vpcf
    // =========================================================================
    const ParticleTranslatePolicy translatePolicy{
        .allowDepthBlend = options.allowDepthBlend,
        .disableDiffuse = options.disableDiffuse
    };

    const int totalSystems = static_cast<int>(systemsToExport.size());
    for (int si = 0; si < totalSystems; ++si) {
        if (context.isCancelled()) {
            cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
            return Core::Result<ParticleImportWorkflowResult>::cancelled(
                QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
        }

        const auto& entry = systemsToExport[si];
        context.updateCurrentMessage(
            QCoreApplication::translate("ParticleImportWorkflow", "Translating particle system (%1/%2): %3")
                .arg(si + 1)
                .arg(totalSystems)
                .arg(entry.system.name));

        ParticleTranslateInput translateInput;
        translateInput.system = &entry.system;
        translateInput.policy = translatePolicy;
        translateInput.systemVpcfPathMap = &systemVpcfPathMap;
        translateInput.resolvedMaterials = &resolvedMaterials;
        translateInput.availableModels = &availableModels;

        auto trRes = ParticleTranslator::translate(translateInput);
        if (trRes.isFailure()) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow", "Failed to translate particle system '%1': %2")
                .arg(entry.system.name, trRes.message());
            workflowResult.warnings.append(warnMsg);
            context.warning(warnMsg);
            workflowResult.totalFailed += 1;
            continue;
        }

        const auto& trVal = trRes.value();
        for (const QString& w : trVal.warnings) {
            const QString fullWarn = QStringLiteral("[%1] %2").arg(entry.system.name, w);
            workflowResult.warnings.append(fullWarn);
            context.warning(fullWarn);
        }

        const auto destOpt = contentAddonDir.resolveBelow(entry.targetVpcfRelPath);
        if (!destOpt.has_value()) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow", "Invalid output path for VPCF: %1").arg(entry.targetVpcfRelPath);
            workflowResult.warnings.append(warnMsg);
            context.warning(warnMsg);
            workflowResult.totalFailed += 1;
            continue;
        }

        auto writeRes = VpcfKv3Writer::writeToFile(trVal.vpcfRoot, *destOpt, contentAddonDir);
        if (writeRes.isFailure()) {
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow", "Failed to write VPCF '%1': %2")
                .arg(entry.targetVpcfRelPath, writeRes.message());
            workflowResult.warnings.append(warnMsg);
            context.warning(warnMsg);
            workflowResult.totalFailed += 1;
            continue;
        }

        const QString vpcfAbsStr = destOpt->toString();
        createdFiles.append(vpcfAbsStr);
        workflowResult.generatedVpcfFiles.append(vpcfAbsStr);
        addFileToCompile(vpcfAbsStr);
        workflowResult.totalConverted += 1;

        context.updateProgress(0.60 + 0.15 * (static_cast<double>(si + 1) / totalSystems));
    }

    if (workflowResult.generatedVpcfFiles.isEmpty()) {
        cleanupGeneratedArtifacts(createdFiles, {}, contentAddonDir, gameAddonDir, context);
        return Core::Result<ParticleImportWorkflowResult>::failure(
            Core::Error::ErrorCode::OperationFailed,
            QCoreApplication::translate("ParticleImportWorkflow", "No .vpcf files were generated from the selected PCF files"));
    }

    // =========================================================================
    // Stage 5 (75% -> 100%): Single-Batch ResourceCompilerTool Compilation
    // =========================================================================
    const int toolTimeoutMs = options.toolTimeoutMs > 0 ? options.toolTimeoutMs : 120000;
    const FilesystemPath rcExe = options.resourceCompilerExe.isEmpty()
        ? Domain::Tool::Cs2PathLayout::resourceCompilerExecutable(options.cs2BaseDir)
        : options.resourceCompilerExe;

    auto compileStepResult = context.runStep(
        QCoreApplication::translate("ParticleImportWorkflow", "Compiling %1 generated resource(s)")
            .arg(filesToCompile.size()),
        1.0,
        [&]() -> Core::Result<Domain::Tool::ResourceCompilerToolResult> {
            Domain::Tool::ResourceCompilerOptions rcOpts;
            rcOpts.gameDir = Domain::Tool::Cs2PathLayout::gameDirectory(options.cs2BaseDir);
            rcOpts.inputFiles = filesToCompile;
            rcOpts.forceCompile = true;
            rcOpts.verbose = true;
            rcOpts.timeoutMs = toolTimeoutMs;
            rcOpts.cancellationToken = context.token();

            return Domain::Tool::ResourceCompilerTool::compileResources(
                rcExe, rcOpts, context.loggingContext());
        });

    // =========================================================================
    // Stage 6: Partial Success & Rollback Cleanup
    // =========================================================================
    if (compileStepResult.isCancelled() || context.isCancelled()) {
        QStringList compiledSoFar;
        if (compileStepResult.hasValue()) {
            compiledSoFar = compileStepResult.value().compiledAssetPaths;
        }
        cleanupGeneratedArtifacts(createdFiles, compiledSoFar, contentAddonDir, gameAddonDir, context);
        return Core::Result<ParticleImportWorkflowResult>::cancelled(
            QCoreApplication::translate("ParticleImportWorkflow", "Particle import was cancelled"));
    }

    const Domain::Tool::ResourceCompilerToolResult rcVal =
        compileStepResult.valueOr(Domain::Tool::ResourceCompilerToolResult{});

    QSet<QString> seenCompiledVpcf;
    for (const QString& p : rcVal.compiledVpcfCPaths) {
        const QString key = QDir::cleanPath(p).toLower();
        if (!key.isEmpty() && !seenCompiledVpcf.contains(key)) {
            seenCompiledVpcf.insert(key);
            workflowResult.compiledVpcfCFiles.append(p);
        }
    }

    // Verify compiled .vpcf_c outputs on disk under gameAddonDir to accurately track Partial Success
    int missingVpcfCompiled = 0;
    for (const QString& vpcfAbs : workflowResult.generatedVpcfFiles) {
        const auto relOpt = AssetPath::fromFilesystemPath(contentAddonDir, FilesystemPath(vpcfAbs));
        if (!relOpt.has_value()) {
            continue;
        }
        const auto vpcfCOpt = gameAddonDir.resolveBelow(relOpt->toString() + QStringLiteral("_c"));
        if (vpcfCOpt.has_value() && Core::FileSystem::FileSystem::isFile(vpcfCOpt->toString())) {
            const QString key = QDir::cleanPath(vpcfCOpt->toString()).toLower();
            if (!seenCompiledVpcf.contains(key)) {
                seenCompiledVpcf.insert(key);
                workflowResult.compiledVpcfCFiles.append(vpcfCOpt->toString());
            }
        } else {
            ++missingVpcfCompiled;
            const QString warnMsg = QCoreApplication::translate(
                "ParticleImportWorkflow", "Particle system failed to compile: %1").arg(relOpt->toString());
            workflowResult.warnings.append(warnMsg);
        }
    }

    workflowResult.totalCompiled = static_cast<int>(workflowResult.compiledVpcfCFiles.size());
    if (workflowResult.totalCompiled == 0) {
        cleanupGeneratedArtifacts(createdFiles, rcVal.compiledAssetPaths, contentAddonDir, gameAddonDir, context);
        const QString failMsg = compileStepResult.isFailure() && !compileStepResult.message().isEmpty()
            ? compileStepResult.message()
            : QCoreApplication::translate("ParticleImportWorkflow", "No particle resources were successfully compiled");
        return Core::Result<ParticleImportWorkflowResult>::failure(
            compileStepResult.isFailure()
                ? compileStepResult.error()
                : Core::Error::Error(Core::Error::ErrorCode::OperationFailed, failMsg),
            failMsg,
            workflowResult);
    }

    for (const QString& err : rcVal.compileErrors) {
        workflowResult.warnings.append(err);
    }
    workflowResult.totalFailed += missingVpcfCompiled;

    context.info(
        QCoreApplication::translate(
            "ParticleImportWorkflow",
            "Native particle import summary: %1 compiled, %2 failed, %3 cascaded, %4 texture(s) exported (%5 CS2 native reused), %6 model(s) converted (%7 CS2 native reused).")
            .arg(workflowResult.totalCompiled)
            .arg(workflowResult.totalFailed)
            .arg(workflowResult.totalCascadedSystems)
            .arg(workflowResult.totalTexturesExported)
            .arg(workflowResult.totalTexturesReusedCs2)
            .arg(workflowResult.totalModelsConverted)
            .arg(workflowResult.totalModelsReusedCs2));

    return Core::Result<ParticleImportWorkflowResult>::success(
        std::move(workflowResult),
        QCoreApplication::translate("ParticleImportWorkflow", "Particle import and compilation completed successfully"));
}

} // namespace Workflow::Particle
