#include "Domain/Map/MapAssetScanner.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QStringView>

#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/KeyValues/KeyValuesReader.h"
#include "Domain/Asset/AssetPath.h"
#include "Domain/Bsp/BspDecompileConfig.h"
#include "Domain/Bsp/Internal/BspFileReader.h"
#include "Domain/Bsp/Internal/BspStructs.h"
#include "Domain/Bsp/Internal/TextureSource.h"
#include "Domain/Package/PackArchive.h"

namespace Domain::Map {

namespace {

struct RawKeyValue {
    QString key;
    QString value;
};

bool isPureInteger(QStringView text) noexcept
{
    const QStringView trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return false;
    }
    qsizetype pos = 0;
    if (trimmed.at(0) == u'-') {
        if (trimmed.size() == 1) {
            return false;
        }
        pos = 1;
    }
    for (; pos < trimmed.size(); ++pos) {
        const QChar c = trimmed.at(pos);
        if (c < u'0' || c > u'9') {
            return false;
        }
    }
    return true;
}

bool hasUnsafePathToken(QStringView normalized) noexcept
{
    if (normalized.contains(u':') || normalized.contains(QStringLiteral(".."))) {
        return true;
    }
    return false;
}

bool hasDisallowedMaterialExtension(QStringView lowerPath) noexcept
{
    static const QStringList kDisallowedExts = {
        QStringLiteral(".vmat"),
        QStringLiteral(".mdl"),
        QStringLiteral(".pcf"),
        QStringLiteral(".vtf"),
        QStringLiteral(".vtex"),
        QStringLiteral(".spr"),
        QStringLiteral(".wav"),
        QStringLiteral(".mp3"),
        QStringLiteral(".raw"),
        QStringLiteral(".txt"),
        QStringLiteral(".vmf"),
        QStringLiteral(".bsp"),
    };
    for (const QString& ext : kDisallowedExts) {
        if (lowerPath.endsWith(ext)) {
            return true;
        }
    }
    return false;
}

QString normalizeMaterialRelativePath(const QString& rawValue)
{
    QString trimmed = rawValue.trimmed();
    if (trimmed.isEmpty() || trimmed.startsWith(u'*') || isPureInteger(trimmed)) {
        return {};
    }

    trimmed.replace(u'\\', u'/');
    while (trimmed.startsWith(u'/')) {
        trimmed.remove(0, 1);
    }
    while (trimmed.contains(QStringLiteral("//"))) {
        trimmed.replace(QStringLiteral("//"), QStringLiteral("/"));
    }

    QString lower = trimmed.toLower();
    if (lower.isEmpty() || hasUnsafePathToken(lower) || hasDisallowedMaterialExtension(lower)) {
        return {};
    }

    if (!lower.startsWith(QStringLiteral("materials/"))) {
        lower.prepend(QStringLiteral("materials/"));
    }
    if (!lower.endsWith(QStringLiteral(".vmt"))) {
        lower.append(QStringLiteral(".vmt"));
    }
    if (lower == QStringLiteral("materials/.vmt") || lower.endsWith(QStringLiteral("/.vmt"))) {
        return {};
    }
    return lower;
}

QString normalizeSkyboxName(const QString& rawValue)
{
    QString norm = rawValue.trimmed();
    if (norm.isEmpty() || isPureInteger(norm)) {
        return {};
    }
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
    if (norm.isEmpty() || hasUnsafePathToken(norm)) {
        return {};
    }
    return norm;
}

QString normalizeModelRelativePath(const QString& rawValue)
{
    const QString trimmed = rawValue.trimmed();
    if (trimmed.isEmpty() || trimmed.startsWith(u'*') || isPureInteger(trimmed)
        || !trimmed.endsWith(QStringLiteral(".mdl"), Qt::CaseInsensitive)) {
        return {};
    }
    return Domain::Asset::AssetPath::normalizeAssetRelativePath(trimmed, u"models/", u".mdl");
}

bool isSkippedMaterialEntityClass(QStringView lowerClassName) noexcept
{
    if (lowerClassName.startsWith(QStringLiteral("func_tank"))) {
        return true;
    }

    static const QSet<QString> kSkippedClasses = {
        QStringLiteral("env_sprite"),
        QStringLiteral("env_sprite_oriented"),
        QStringLiteral("env_sprite_clientside"),
        QStringLiteral("env_glow"),
        QStringLiteral("env_spritetrail"),
        QStringLiteral("env_sun"),
        QStringLiteral("env_beam"),
        QStringLiteral("env_laser"),
        QStringLiteral("point_tesla"),
        QStringLiteral("env_smokestack"),
        QStringLiteral("env_smoketrail"),
        QStringLiteral("env_explosion"),
        QStringLiteral("env_ar2explosion"),
        QStringLiteral("func_smokevolume"),
        QStringLiteral("func_dustcloud"),
        QStringLiteral("func_dustmotes"),
        QStringLiteral("env_shooter"),
        QStringLiteral("gibshooter"),
        QStringLiteral("env_projectedtexture"),
        QStringLiteral("sunlight_shadow_control"),
    };
    return kSkippedClasses.contains(lowerClassName.toString());
}

bool isScreenOverlaySlotKey(QStringView lowerKey) noexcept
{
    if (!lowerKey.startsWith(QStringLiteral("overlayname"))) {
        return false;
    }
    const QStringView suffix = lowerKey.sliced(11);
    bool ok = false;
    const int idx = suffix.toInt(&ok);
    return ok && idx >= 1 && idx <= 10;
}

class MaterialCollector {
public:
    explicit MaterialCollector(MapMaterialScanResult& result)
        : m_result(result)
    {
    }

    void addMaterial(const QString& rawValue)
    {
        const QString normalized = normalizeMaterialRelativePath(rawValue);
        if (normalized.isEmpty() || m_seenMaterials.contains(normalized)) {
            return;
        }
        m_seenMaterials.insert(normalized);
        m_result.materialRelativePaths.append(normalized);
    }

    void addSkybox(const QString& rawValue)
    {
        const QString normalized = normalizeSkyboxName(rawValue);
        if (normalized.isEmpty() || m_seenSkyboxes.contains(normalized)) {
            return;
        }
        m_seenSkyboxes.insert(normalized);
        m_result.skyboxNames.append(normalized);
    }

    void addWarning(const QString& warning)
    {
        if (!warning.isEmpty() && !m_seenWarnings.contains(warning)) {
            m_seenWarnings.insert(warning);
            m_result.warnings.append(warning);
        }
    }

    template <typename KvRange>
    void collectEntity(const QString& className, const KvRange& keyValues)
    {
        const QString lowerClass = className.trimmed().toLower();
        if (lowerClass == QStringLiteral("world") || lowerClass == QStringLiteral("worldspawn")) {
            for (const auto& kv : keyValues) {
                const QString lowerKey = kv.key.trimmed().toLower();
                if (lowerKey == QStringLiteral("skyname")) {
                    addSkybox(kv.value);
                } else if (lowerKey == QStringLiteral("detailmaterial")) {
                    addMaterial(kv.value);
                }
            }
            return;
        }

        if (isSkippedMaterialEntityClass(lowerClass)) {
            return;
        }

        const bool isSkyboxSwapper = (lowerClass == QStringLiteral("skybox_swapper"));
        const bool isDecal = (lowerClass == QStringLiteral("infodecal")
            || lowerClass == QStringLiteral("info_projecteddecal"));
        const bool isMaterialModify = (lowerClass == QStringLiteral("material_modify_control"));
        const bool isScreenOverlay = (lowerClass == QStringLiteral("env_screenoverlay"));
        const bool isShatterGlass = (lowerClass == QStringLiteral("func_shatterglass"));

        for (const auto& kv : keyValues) {
            const QString lowerKey = kv.key.trimmed().toLower();
            if (isSkyboxSwapper && lowerKey == QStringLiteral("skyboxname")) {
                addSkybox(kv.value);
            } else if (isDecal && lowerKey == QStringLiteral("texture")) {
                addMaterial(kv.value);
            } else if (isMaterialModify && lowerKey == QStringLiteral("materialname")) {
                addMaterial(kv.value);
            } else if (isScreenOverlay && isScreenOverlaySlotKey(lowerKey)) {
                addMaterial(kv.value);
            } else if (isShatterGlass
                && (lowerKey == QStringLiteral("damagedmaterial")
                    || lowerKey == QStringLiteral("secondary_material"))) {
                addMaterial(kv.value);
            } else if (lowerKey == QStringLiteral("material")
                || lowerKey == QStringLiteral("overlaymaterial")
                || lowerKey == QStringLiteral("ropematerial")
                || lowerKey == QStringLiteral("detailmaterial")
                || lowerKey == QStringLiteral("materialoverride")) {
                addMaterial(kv.value);
            }
        }
    }

private:
    MapMaterialScanResult& m_result;
    QSet<QString> m_seenMaterials;
    QSet<QString> m_seenSkyboxes;
    QSet<QString> m_seenWarnings;
};

class ModelCollector {
public:
    explicit ModelCollector(MapModelScanResult& result)
        : m_result(result)
    {
    }

    void addModel(const QString& rawValue)
    {
        const QString normalized = normalizeModelRelativePath(rawValue);
        if (normalized.isEmpty() || m_seenModels.contains(normalized)) {
            return;
        }
        m_seenModels.insert(normalized);
        m_result.modelRelativePaths.append(normalized);
    }

    void addWarning(const QString& warning)
    {
        if (!warning.isEmpty() && !m_seenWarnings.contains(warning)) {
            m_seenWarnings.insert(warning);
            m_result.warnings.append(warning);
        }
    }

private:
    MapModelScanResult& m_result;
    QSet<QString> m_seenModels;
    QSet<QString> m_seenWarnings;
};

QString canonicalLookupKey(const Core::Path::FilesystemPath& path)
{
    const Core::Path::FilesystemPath canonical = path.exists() ? path.canonicalPath() : path.absolutePath();
    QString key = canonical.toString();
    key.replace(u'\\', u'/');
    return key.toLower();
}

std::optional<Core::Path::FilesystemPath> resolveInstanceVmfPath(
    const QString& rawInstanceFile,
    const Core::Path::FilesystemPath& parentVmfPath,
    const std::vector<Core::Path::FilesystemPath>& instanceSearchDirs)
{
    QString cleaned = rawInstanceFile.trimmed();
    if (cleaned.isEmpty()) {
        return std::nullopt;
    }
    cleaned.replace(u'\\', u'/');
    if (!cleaned.endsWith(QStringLiteral(".vmf"), Qt::CaseInsensitive)) {
        cleaned.append(QStringLiteral(".vmf"));
    }

    if (QDir::isAbsolutePath(cleaned)) {
        const Core::Path::FilesystemPath absCandidate(QDir::cleanPath(cleaned));
        if (absCandidate.exists() && absCandidate.isFile()) {
            return absCandidate;
        }
        return std::nullopt;
    }

    auto tryBaseDir = [&](const Core::Path::FilesystemPath& baseDir) -> std::optional<Core::Path::FilesystemPath> {
        if (baseDir.isEmpty()) {
            return std::nullopt;
        }
        const QString joined = QDir::cleanPath(QDir(baseDir.toString()).filePath(cleaned));
        const Core::Path::FilesystemPath candidate(joined);
        if (candidate.exists() && candidate.isFile()) {
            return candidate;
        }
        return std::nullopt;
    };

    if (auto localHit = tryBaseDir(parentVmfPath.parentPath()); localHit.has_value()) {
        return localHit;
    }
    for (const auto& dir : instanceSearchDirs) {
        if (auto dirHit = tryBaseDir(dir); dirHit.has_value()) {
            return dirHit;
        }
    }
    return std::nullopt;
}

enum class VmfSectionKind : int {
    Root,
    World,
    Entity,
    Solid,
    Side,
    Other,
};

Core::Result<void> scanVmfRecursive(
    const Core::Path::FilesystemPath& vmfPath,
    const MapMaterialScanOptions& options,
    int depth,
    QSet<QString>& activeStack,
    QSet<QString>& scannedFiles,
    MaterialCollector& collector,
    MapMaterialScanResult& result)
{
    if (options.token.isCancelled()) {
        return Core::Result<void>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
    }

    const QString fileKey = canonicalLookupKey(vmfPath);
    if (activeStack.contains(fileKey)) {
        collector.addWarning(QCoreApplication::translate(
            "MapAssetScanner",
            "Skipping cyclic func_instance reference: %1").arg(vmfPath.toString()));
        return Core::Result<void>::success();
    }
    if (scannedFiles.contains(fileKey)) {
        return Core::Result<void>::success();
    }

    QFile file(vmfPath.toString());
    if (!file.open(QIODevice::ReadOnly)) {
        return Core::Result<void>::failure(
            Core::Error::ErrorCode::ReadFailed,
            QCoreApplication::translate("MapAssetScanner", "Failed to open VMF file: %1").arg(vmfPath.toString()),
            file.errorString());
    }

    activeStack.insert(fileKey);
    scannedFiles.insert(fileKey);

    QStringList pendingInstances;
    {
        Core::KeyValues::KeyValuesReader reader(&file, Core::KeyValues::KeyValuesReadOptions::vmf());
        std::vector<VmfSectionKind> sectionStack;
        sectionStack.push_back(VmfSectionKind::Root);

        QString currentEntityClass;
        std::vector<RawKeyValue> currentEntityKvs;
        int eventCounter = 0;

        while (true) {
            if ((++eventCounter & 0x3FF) == 0 && options.token.isCancelled()) {
                activeStack.remove(fileKey);
                return Core::Result<void>::cancelled(
                    QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
            }

            auto evRes = reader.readNext();
            if (evRes.isFailure()) {
                activeStack.remove(fileKey);
                return Core::Result<void>::failure(
                    evRes.error(),
                    QCoreApplication::translate("MapAssetScanner", "Failed to parse VMF file '%1': %2")
                        .arg(vmfPath.toString(), evRes.message()));
            }

            const auto ev = evRes.value();
            if (ev == Core::KeyValues::KeyValuesEventType::EndOfDocument) {
                break;
            }

            if (ev == Core::KeyValues::KeyValuesEventType::BeginSection) {
                const VmfSectionKind parentKind = sectionStack.back();
                const QString lowerSec = reader.name().trimmed().toLower();

                if (parentKind == VmfSectionKind::Root) {
                    if (lowerSec == QStringLiteral("world")) {
                        sectionStack.push_back(VmfSectionKind::World);
                        currentEntityClass = QStringLiteral("world");
                        currentEntityKvs.clear();
                    } else if (lowerSec == QStringLiteral("entity")) {
                        sectionStack.push_back(VmfSectionKind::Entity);
                        currentEntityClass.clear();
                        currentEntityKvs.clear();
                    } else {
                        auto skipRes = reader.skipCurrentSection();
                        if (skipRes.isFailure()) {
                            activeStack.remove(fileKey);
                            return Core::Result<void>::failure(
                                skipRes.error(),
                                QCoreApplication::translate("MapAssetScanner", "Failed to parse VMF file '%1': %2")
                                    .arg(vmfPath.toString(), skipRes.message()));
                        }
                    }
                } else if (parentKind == VmfSectionKind::World || parentKind == VmfSectionKind::Entity) {
                    if (lowerSec == QStringLiteral("solid")) {
                        sectionStack.push_back(VmfSectionKind::Solid);
                    } else {
                        auto skipRes = reader.skipCurrentSection();
                        if (skipRes.isFailure()) {
                            activeStack.remove(fileKey);
                            return Core::Result<void>::failure(
                                skipRes.error(),
                                QCoreApplication::translate("MapAssetScanner", "Failed to parse VMF file '%1': %2")
                                    .arg(vmfPath.toString(), skipRes.message()));
                        }
                    }
                } else if (parentKind == VmfSectionKind::Solid) {
                    if (lowerSec == QStringLiteral("side")) {
                        sectionStack.push_back(VmfSectionKind::Side);
                    } else {
                        auto skipRes = reader.skipCurrentSection();
                        if (skipRes.isFailure()) {
                            activeStack.remove(fileKey);
                            return Core::Result<void>::failure(
                                skipRes.error(),
                                QCoreApplication::translate("MapAssetScanner", "Failed to parse VMF file '%1': %2")
                                    .arg(vmfPath.toString(), skipRes.message()));
                        }
                    }
                } else {
                    auto skipRes = reader.skipCurrentSection();
                    if (skipRes.isFailure()) {
                        activeStack.remove(fileKey);
                        return Core::Result<void>::failure(
                            skipRes.error(),
                            QCoreApplication::translate("MapAssetScanner", "Failed to parse VMF file '%1': %2")
                                .arg(vmfPath.toString(), skipRes.message()));
                    }
                }
            } else if (ev == Core::KeyValues::KeyValuesEventType::EndSection) {
                if (sectionStack.size() > 1) {
                    const VmfSectionKind ended = sectionStack.back();
                    sectionStack.pop_back();
                    if (ended == VmfSectionKind::World || ended == VmfSectionKind::Entity) {
                        collector.collectEntity(currentEntityClass, currentEntityKvs);
                        if (ended == VmfSectionKind::Entity
                            && currentEntityClass.compare(QStringLiteral("func_instance"), Qt::CaseInsensitive) == 0) {
                            for (const auto& kv : currentEntityKvs) {
                                if (kv.key.compare(QStringLiteral("file"), Qt::CaseInsensitive) == 0) {
                                    const QString instanceFile = kv.value.trimmed();
                                    if (!instanceFile.isEmpty()) {
                                        pendingInstances.append(instanceFile);
                                    }
                                    break;
                                }
                            }
                        }
                        currentEntityClass.clear();
                        currentEntityKvs.clear();
                    }
                }
            } else if (ev == Core::KeyValues::KeyValuesEventType::Property) {
                const VmfSectionKind curKind = sectionStack.back();
                if (curKind == VmfSectionKind::Side) {
                    if (reader.name().compare(QStringLiteral("material"), Qt::CaseInsensitive) == 0) {
                        collector.addMaterial(reader.value());
                    }
                } else if (curKind == VmfSectionKind::World || curKind == VmfSectionKind::Entity) {
                    if (curKind == VmfSectionKind::Entity
                        && reader.name().compare(QStringLiteral("classname"), Qt::CaseInsensitive) == 0) {
                        currentEntityClass = reader.value().trimmed();
                    } else {
                        currentEntityKvs.push_back(RawKeyValue{reader.name(), reader.value()});
                    }
                }
            }
        }
    }
    file.close();

    // Recursively scan func_instance sub-VMFs after releasing the current file handle.
    for (const QString& rawInstanceFile : pendingInstances) {
        if (options.token.isCancelled()) {
            activeStack.remove(fileKey);
            return Core::Result<void>::cancelled(
                QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
        }

        if (depth >= options.maxInstanceDepth) {
            collector.addWarning(QCoreApplication::translate(
                "MapAssetScanner",
                "Reached maximum func_instance recursion depth (%1) at '%2'")
                .arg(options.maxInstanceDepth)
                .arg(rawInstanceFile));
            continue;
        }

        const auto resolvedOpt = resolveInstanceVmfPath(rawInstanceFile, vmfPath, options.instanceSearchDirs);
        if (!resolvedOpt.has_value()) {
            collector.addWarning(QCoreApplication::translate(
                "MapAssetScanner",
                "Could not locate func_instance VMF '%1' referenced by '%2'")
                .arg(rawInstanceFile, vmfPath.fileName()));
            continue;
        }

        const QString instKey = canonicalLookupKey(*resolvedOpt);
        const bool alreadyScanned = scannedFiles.contains(instKey);
        const bool isCyclic = activeStack.contains(instKey);

        auto subRes = scanVmfRecursive(
            *resolvedOpt,
            options,
            depth + 1,
            activeStack,
            scannedFiles,
            collector,
            result);
        if (subRes.isCancelled()) {
            activeStack.remove(fileKey);
            return subRes;
        }
        if (subRes.isFailure()) {
            collector.addWarning(QCoreApplication::translate(
                "MapAssetScanner",
                "Failed to scan func_instance VMF '%1': %2")
                .arg(resolvedOpt->toString(), subRes.message()));
            continue;
        }
        if (!alreadyScanned && !isCyclic) {
            result.instancesScanned += 1;
        }
    }

    activeStack.remove(fileKey);
    return Core::Result<void>::success();
}

Core::Result<void> scanVmfModelsRecursive(
    const Core::Path::FilesystemPath& vmfPath,
    const MapModelScanOptions& options,
    int depth,
    QSet<QString>& activeStack,
    QSet<QString>& scannedFiles,
    ModelCollector& collector,
    MapModelScanResult& result)
{
    if (options.token.isCancelled()) {
        return Core::Result<void>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map model scan was cancelled"));
    }

    const QString fileKey = canonicalLookupKey(vmfPath);
    if (activeStack.contains(fileKey)) {
        collector.addWarning(QCoreApplication::translate(
            "MapAssetScanner",
            "Skipping cyclic func_instance reference: %1").arg(vmfPath.toString()));
        return Core::Result<void>::success();
    }
    if (scannedFiles.contains(fileKey)) {
        return Core::Result<void>::success();
    }

    QFile file(vmfPath.toString());
    if (!file.open(QIODevice::ReadOnly)) {
        return Core::Result<void>::failure(
            Core::Error::ErrorCode::ReadFailed,
            QCoreApplication::translate("MapAssetScanner", "Failed to open VMF file: %1").arg(vmfPath.toString()),
            file.errorString());
    }

    activeStack.insert(fileKey);
    scannedFiles.insert(fileKey);

    QStringList pendingInstances;
    {
        Core::KeyValues::KeyValuesReader reader(&file, Core::KeyValues::KeyValuesReadOptions::vmf());
        std::vector<VmfSectionKind> sectionStack;
        sectionStack.push_back(VmfSectionKind::Root);

        QString currentEntityClass;
        QString currentInstanceFile;
        int eventCounter = 0;

        while (true) {
            if ((++eventCounter & 0x3FF) == 0 && options.token.isCancelled()) {
                activeStack.remove(fileKey);
                return Core::Result<void>::cancelled(
                    QCoreApplication::translate("MapAssetScanner", "Map model scan was cancelled"));
            }

            auto evRes = reader.readNext();
            if (evRes.isFailure()) {
                activeStack.remove(fileKey);
                return Core::Result<void>::failure(
                    evRes.error(),
                    QCoreApplication::translate("MapAssetScanner", "Failed to parse VMF file '%1': %2")
                        .arg(vmfPath.toString(), evRes.message()));
            }

            const auto ev = evRes.value();
            if (ev == Core::KeyValues::KeyValuesEventType::EndOfDocument) {
                break;
            }

            if (ev == Core::KeyValues::KeyValuesEventType::BeginSection) {
                const VmfSectionKind parentKind = sectionStack.back();
                const QString lowerSec = reader.name().trimmed().toLower();

                if (parentKind == VmfSectionKind::Root && lowerSec == QStringLiteral("entity")) {
                    sectionStack.push_back(VmfSectionKind::Entity);
                    currentEntityClass.clear();
                    currentInstanceFile.clear();
                } else {
                    auto skipRes = reader.skipCurrentSection();
                    if (skipRes.isFailure()) {
                        activeStack.remove(fileKey);
                        return Core::Result<void>::failure(
                            skipRes.error(),
                            QCoreApplication::translate("MapAssetScanner", "Failed to parse VMF file '%1': %2")
                                .arg(vmfPath.toString(), skipRes.message()));
                    }
                }
            } else if (ev == Core::KeyValues::KeyValuesEventType::EndSection) {
                if (sectionStack.size() > 1) {
                    const VmfSectionKind ended = sectionStack.back();
                    sectionStack.pop_back();
                    if (ended == VmfSectionKind::Entity) {
                        if (currentEntityClass.compare(QStringLiteral("func_instance"), Qt::CaseInsensitive) == 0
                            && !currentInstanceFile.isEmpty()) {
                            pendingInstances.append(currentInstanceFile);
                        }
                        currentEntityClass.clear();
                        currentInstanceFile.clear();
                    }
                }
            } else if (ev == Core::KeyValues::KeyValuesEventType::Property) {
                if (sectionStack.back() == VmfSectionKind::Entity) {
                    if (reader.name().compare(QStringLiteral("classname"), Qt::CaseInsensitive) == 0) {
                        currentEntityClass = reader.value().trimmed();
                    } else if (reader.name().compare(QStringLiteral("model"), Qt::CaseInsensitive) == 0) {
                        collector.addModel(reader.value());
                    } else if (reader.name().compare(QStringLiteral("file"), Qt::CaseInsensitive) == 0) {
                        const QString instFile = reader.value().trimmed();
                        if (!instFile.isEmpty()) {
                            currentInstanceFile = instFile;
                        }
                    }
                }
            }
        }
    }
    file.close();

    // Recursively scan func_instance sub-VMFs after releasing the current file handle.
    for (const QString& rawInstanceFile : pendingInstances) {
        if (options.token.isCancelled()) {
            activeStack.remove(fileKey);
            return Core::Result<void>::cancelled(
                QCoreApplication::translate("MapAssetScanner", "Map model scan was cancelled"));
        }

        if (depth >= options.maxInstanceDepth) {
            collector.addWarning(QCoreApplication::translate(
                "MapAssetScanner",
                "Reached maximum func_instance recursion depth (%1) at '%2'")
                .arg(options.maxInstanceDepth)
                .arg(rawInstanceFile));
            continue;
        }

        const auto resolvedOpt = resolveInstanceVmfPath(rawInstanceFile, vmfPath, options.instanceSearchDirs);
        if (!resolvedOpt.has_value()) {
            collector.addWarning(QCoreApplication::translate(
                "MapAssetScanner",
                "Could not locate func_instance VMF '%1' referenced by '%2'")
                .arg(rawInstanceFile, vmfPath.fileName()));
            continue;
        }

        const QString instKey = canonicalLookupKey(*resolvedOpt);
        const bool alreadyScanned = scannedFiles.contains(instKey);
        const bool isCyclic = activeStack.contains(instKey);

        auto subRes = scanVmfModelsRecursive(
            *resolvedOpt,
            options,
            depth + 1,
            activeStack,
            scannedFiles,
            collector,
            result);
        if (subRes.isCancelled()) {
            activeStack.remove(fileKey);
            return subRes;
        }
        if (subRes.isFailure()) {
            collector.addWarning(QCoreApplication::translate(
                "MapAssetScanner",
                "Failed to scan func_instance VMF '%1': %2")
                .arg(resolvedOpt->toString(), subRes.message()));
            continue;
        }
        if (!alreadyScanned && !isCyclic) {
            result.instancesScanned += 1;
        }
    }

    activeStack.remove(fileKey);
    return Core::Result<void>::success();
}

} // namespace

Core::Result<MapMaterialScanResult> MapAssetScanner::scanMaterials(
    const Core::Path::FilesystemPath& mapPath,
    const MapMaterialScanOptions& options)
{
    if (options.token.isCancelled()) {
        return Core::Result<MapMaterialScanResult>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
    }
    if (mapPath.isEmpty() || !mapPath.exists() || !mapPath.isFile()) {
        return Core::Result<MapMaterialScanResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("MapAssetScanner", "Map file does not exist: %1").arg(mapPath.toString()),
            mapPath.toString());
    }

    const QString ext = mapPath.extension().toLower();
    if (ext == QStringLiteral(".vmf") || ext == QStringLiteral("vmf")) {
        return scanVmfMaterials(mapPath, options);
    }
    if (ext == QStringLiteral(".bsp") || ext == QStringLiteral("bsp")) {
        return scanBspMaterials(mapPath, options);
    }

    return Core::Result<MapMaterialScanResult>::failure(
        Core::Error::ErrorCode::InvalidArgument,
        QCoreApplication::translate("MapAssetScanner", "Unsupported map file format (expected .vmf or .bsp): %1")
            .arg(mapPath.fileName()),
        mapPath.toString());
}

Core::Result<MapMaterialScanResult> MapAssetScanner::scanVmfMaterials(
    const Core::Path::FilesystemPath& vmfPath,
    const MapMaterialScanOptions& options)
{
    if (options.token.isCancelled()) {
        return Core::Result<MapMaterialScanResult>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
    }
    if (vmfPath.isEmpty() || !vmfPath.exists() || !vmfPath.isFile()) {
        return Core::Result<MapMaterialScanResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("MapAssetScanner", "VMF file does not exist: %1").arg(vmfPath.toString()),
            vmfPath.toString());
    }

    MapMaterialScanResult result;
    result.isBsp = false;
    MaterialCollector collector(result);
    QSet<QString> activeStack;
    QSet<QString> scannedFiles;

    auto res = scanVmfRecursive(vmfPath, options, 0, activeStack, scannedFiles, collector, result);
    if (res.isCancelled()) {
        return Core::Result<MapMaterialScanResult>::cancelled(res.message());
    }
    if (res.isFailure()) {
        return Core::Result<MapMaterialScanResult>::failure(res.error(), res.message());
    }
    return Core::Result<MapMaterialScanResult>::success(std::move(result));
}

Core::Result<MapMaterialScanResult> MapAssetScanner::scanBspMaterials(
    const Core::Path::FilesystemPath& bspPath,
    const MapMaterialScanOptions& options)
{
    if (options.token.isCancelled()) {
        return Core::Result<MapMaterialScanResult>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
    }
    if (bspPath.isEmpty() || !bspPath.exists() || !bspPath.isFile()) {
        return Core::Result<MapMaterialScanResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("MapAssetScanner", "BSP file does not exist: %1").arg(bspPath.toString()),
            bspPath.toString());
    }

    Core::Error::ExecutionContext guardCtx{
        .stage = QStringLiteral("Scanning BSP map materials"),
        .resourcePath = bspPath.toString()
    };

    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<MapMaterialScanResult> {
        Domain::Bsp::BspDecompileConfig cfg;
        cfg.token = options.token;
        cfg.loadLumpFiles = false;
        cfg.fixCubemapTextures = true;

        auto bspRes = Domain::Bsp::Internal::BspFile::open(
            bspPath,
            /*defaultAppId=*/0,
            /*loadExternalLumpFiles=*/false,
            cfg);
        if (bspRes.isCancelled()) {
            return Core::Result<MapMaterialScanResult>::cancelled(bspRes.message());
        }
        if (bspRes.isFailure()) {
            return Core::Result<MapMaterialScanResult>::failure(bspRes.error(), bspRes.message());
        }

        if (options.token.isCancelled()) {
            return Core::Result<MapMaterialScanResult>::cancelled(
                QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
        }

        Domain::Bsp::Internal::BspFile bspFile = std::move(bspRes.value());
        Domain::Bsp::Internal::BspFileReader reader(bspFile, cfg);

        MapMaterialScanResult result;
        result.isBsp = true;
        MaterialCollector collector(result);

        // 1. Load texinfo/texdata/cubemaps and unpatch cubemap, _wvt_patch, and _depth_N material names.
        Domain::Bsp::Internal::TextureSource textureSource(reader, cfg);
        const auto& fixedTexnames = textureSource.fixedTextureNames();
        for (const QString& texname : fixedTexnames) {
            collector.addMaterial(texname);
        }

        if (options.token.isCancelled()) {
            return Core::Result<MapMaterialScanResult>::cancelled(
                QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
        }

        // 2. Verify compiled overlay references against unpatched texture names.
        reader.loadOverlays();
        const auto& data = reader.data();
        for (const auto& overlay : data.overlays) {
            if (const auto matOpt = Domain::Bsp::Internal::TextureSource::textureName(
                    overlay.texinfo,
                    data.texinfos,
                    data.texdatas,
                    fixedTexnames);
                matOpt.has_value()) {
                collector.addMaterial(*matOpt);
            }
        }

        if (options.token.isCancelled()) {
            return Core::Result<MapMaterialScanResult>::cancelled(
                QCoreApplication::translate("MapAssetScanner", "Map material scan was cancelled"));
        }

        // 3. Parse LUMP_ENTITIES using the shared VMF/BSP entity KV rules (worldspawn skyname, decals, ropes, etc.).
        reader.loadEntities();
        for (const auto& entity : data.entities) {
            collector.collectEntity(entity.className(), entity.keyValues());
        }

        return Core::Result<MapMaterialScanResult>::success(std::move(result));
    }, guardCtx);
}

Core::Result<MapModelScanResult> MapAssetScanner::scanModels(
    const Core::Path::FilesystemPath& mapPath,
    const MapModelScanOptions& options)
{
    if (options.token.isCancelled()) {
        return Core::Result<MapModelScanResult>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map model scan was cancelled"));
    }
    if (mapPath.isEmpty() || !mapPath.exists() || !mapPath.isFile()) {
        return Core::Result<MapModelScanResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("MapAssetScanner", "Map file does not exist: %1").arg(mapPath.toString()),
            mapPath.toString());
    }

    const QString ext = mapPath.extension().toLower();
    if (ext == QStringLiteral(".vmf") || ext == QStringLiteral("vmf")) {
        return scanVmfModels(mapPath, options);
    }
    if (ext == QStringLiteral(".bsp") || ext == QStringLiteral("bsp")) {
        return scanBspModels(mapPath, options);
    }

    return Core::Result<MapModelScanResult>::failure(
        Core::Error::ErrorCode::InvalidArgument,
        QCoreApplication::translate("MapAssetScanner", "Unsupported map file format (expected .vmf or .bsp): %1")
            .arg(mapPath.fileName()),
        mapPath.toString());
}

Core::Result<MapModelScanResult> MapAssetScanner::scanVmfModels(
    const Core::Path::FilesystemPath& vmfPath,
    const MapModelScanOptions& options)
{
    if (options.token.isCancelled()) {
        return Core::Result<MapModelScanResult>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map model scan was cancelled"));
    }
    if (vmfPath.isEmpty() || !vmfPath.exists() || !vmfPath.isFile()) {
        return Core::Result<MapModelScanResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("MapAssetScanner", "VMF file does not exist: %1").arg(vmfPath.toString()),
            vmfPath.toString());
    }

    MapModelScanResult result;
    result.isBsp = false;
    ModelCollector collector(result);
    QSet<QString> activeStack;
    QSet<QString> scannedFiles;

    auto res = scanVmfModelsRecursive(vmfPath, options, 0, activeStack, scannedFiles, collector, result);
    if (res.isCancelled()) {
        return Core::Result<MapModelScanResult>::cancelled(res.message());
    }
    if (res.isFailure()) {
        return Core::Result<MapModelScanResult>::failure(res.error(), res.message());
    }
    return Core::Result<MapModelScanResult>::success(std::move(result));
}

Core::Result<MapModelScanResult> MapAssetScanner::scanBspModels(
    const Core::Path::FilesystemPath& bspPath,
    const MapModelScanOptions& options)
{
    if (options.token.isCancelled()) {
        return Core::Result<MapModelScanResult>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map model scan was cancelled"));
    }
    if (bspPath.isEmpty() || !bspPath.exists() || !bspPath.isFile()) {
        return Core::Result<MapModelScanResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("MapAssetScanner", "BSP file does not exist: %1").arg(bspPath.toString()),
            bspPath.toString());
    }

    Core::Error::ExecutionContext guardCtx{
        .stage = QStringLiteral("Scanning BSP map models"),
        .resourcePath = bspPath.toString()
    };

    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<MapModelScanResult> {
        Domain::Bsp::BspDecompileConfig cfg;
        cfg.token = options.token;
        cfg.loadLumpFiles = false;

        auto bspRes = Domain::Bsp::Internal::BspFile::open(
            bspPath,
            /*defaultAppId=*/0,
            /*loadExternalLumpFiles=*/false,
            cfg);
        if (bspRes.isCancelled()) {
            return Core::Result<MapModelScanResult>::cancelled(bspRes.message());
        }
        if (bspRes.isFailure()) {
            return Core::Result<MapModelScanResult>::failure(bspRes.error(), bspRes.message());
        }

        if (options.token.isCancelled()) {
            return Core::Result<MapModelScanResult>::cancelled(
                QCoreApplication::translate("MapAssetScanner", "Map model scan was cancelled"));
        }

        Domain::Bsp::Internal::BspFile bspFile = std::move(bspRes.value());
        Domain::Bsp::Internal::BspFileReader reader(bspFile, cfg);

        MapModelScanResult result;
        result.isBsp = true;
        ModelCollector collector(result);

        // 1. Extract static prop model dictionary from LUMP_GAME_LUMP 'sprp'.
        reader.loadStaticProps();
        const auto& data = reader.data();
        for (const QString& propName : data.staticPropName) {
            collector.addModel(propName);
        }

        if (options.token.isCancelled()) {
            return Core::Result<MapModelScanResult>::cancelled(
                QCoreApplication::translate("MapAssetScanner", "Map model scan was cancelled"));
        }

        // 2. Scan LUMP_ENTITIES for entity "model" keyvalues ending in ".mdl".
        reader.loadEntities();
        for (const auto& entity : data.entities) {
            for (const auto& kv : entity.keyValues()) {
                if (kv.key.trimmed().compare(QStringLiteral("model"), Qt::CaseInsensitive) == 0) {
                    collector.addModel(kv.value);
                }
            }
        }

        return Core::Result<MapModelScanResult>::success(std::move(result));
    }, guardCtx);
}

namespace {

QString normalizeManifestPcfPath(QString raw)
{
    raw = raw.trimmed();
    // Strip Source 1 precache prefix ('!') used in particles_manifest.txt / <map>_particles.txt
    while (raw.startsWith(QLatin1Char('!'))) {
        raw.remove(0, 1);
        raw = raw.trimmed();
    }
    raw.replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (raw.startsWith(QLatin1String("./"))) {
        raw.remove(0, 2);
    }
    while (raw.startsWith(QLatin1Char('/'))) {
        raw.remove(0, 1);
    }
    if (raw.isEmpty() || hasUnsafePathToken(raw)) {
        return {};
    }
    if (!raw.endsWith(QLatin1String(".pcf"), Qt::CaseInsensitive)) {
        return {};
    }
    return Domain::Asset::AssetPath::normalizeAssetRelativePath(raw, u"particles/", u".pcf");
}

void parseParticleManifestBytes(
    const QByteArray& rawBytes,
    const QString& sourceLabel,
    QSet<QString>& seenPcfs,
    MapParticleScanResult& result)
{
    QByteArray utf8 = rawBytes;
    if (utf8.startsWith("\xEF\xBB\xBF")) {
        utf8.remove(0, 3);
    }

    Core::KeyValues::KeyValuesReadOptions kvOpts;
    kvOpts.unescapeStrings = false;
    kvOpts.supportConditionals = true;
    kvOpts.stopUnquotedAtBraces = true;

    Core::KeyValues::KeyValuesReader reader(utf8, kvOpts);
    while (true) {
        auto evRes = reader.readNext();
        if (evRes.isFailure()) {
            result.warnings.append(
                QCoreApplication::translate("MapAssetScanner", "Partial parse warning in '%1': %2")
                    .arg(sourceLabel, evRes.message()));
            break;
        }
        const auto ev = evRes.value();
        if (ev == Core::KeyValues::KeyValuesEventType::EndOfDocument) {
            break;
        }
        if (ev == Core::KeyValues::KeyValuesEventType::Property
            && reader.name().trimmed().compare(QStringLiteral("file"), Qt::CaseInsensitive) == 0) {
            const QString norm = normalizeManifestPcfPath(reader.value());
            if (!norm.isEmpty() && !seenPcfs.contains(norm)) {
                seenPcfs.insert(norm);
                result.pcfRelativePaths.append(norm);
            }
        }
    }
}

QByteArray bytesToQByteArray(const std::vector<std::byte>& bytes)
{
    if (bytes.empty()) {
        return {};
    }
    QByteArray out(static_cast<qsizetype>(bytes.size()), Qt::Uninitialized);
    std::memcpy(out.data(), bytes.data(), bytes.size());
    return out;
}

} // namespace

Core::Result<MapParticleScanResult> MapAssetScanner::scanBspParticles(
    const Core::Path::FilesystemPath& bspPath,
    const MapParticleScanOptions& options)
{
    if (options.token.isCancelled()) {
        return Core::Result<MapParticleScanResult>::cancelled(
            QCoreApplication::translate("MapAssetScanner", "Map particle scan was cancelled"));
    }
    if (bspPath.isEmpty() || !bspPath.exists() || !bspPath.isFile()) {
        return Core::Result<MapParticleScanResult>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("MapAssetScanner", "BSP file does not exist: %1").arg(bspPath.toString()),
            bspPath.toString());
    }

    const QString ext = bspPath.extension().toLower();
    if (ext != QStringLiteral(".bsp") && ext != QStringLiteral("bsp")) {
        return Core::Result<MapParticleScanResult>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("MapAssetScanner", "Only BSP map files are supported for particle scanning: %1")
                .arg(bspPath.fileName()),
            bspPath.toString());
    }

    Core::Error::ExecutionContext guardCtx{
        .stage = QStringLiteral("Scanning BSP map particles"),
        .resourcePath = bspPath.toString()
    };

    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<MapParticleScanResult> {
        auto archiveRes = Domain::Package::PackArchive::open(bspPath, options.token);
        if (archiveRes.isCancelled()) {
            return Core::Result<MapParticleScanResult>::cancelled(archiveRes.message());
        }
        if (archiveRes.isFailure()) {
            return Core::Result<MapParticleScanResult>::failure(archiveRes.error(), archiveRes.message());
        }

        const QFileInfo bspInfo(bspPath.toString());
        const QString mapStem = bspInfo.completeBaseName();
        const QString expectedManifestLower = QStringLiteral("maps/%1_particles.txt").arg(mapStem).toLower();

        MapParticleScanResult result;
        result.isBsp = true;
        QSet<QString> seenPcfs;

        const auto& archive = archiveRes.value();
        auto entriesRes = archive.listEntries();
        if (entriesRes.isSuccess()) {
            QStringList exactManifests;
            QStringList otherManifests;
            QStringList packedPcfs;

            for (const QString& rawEntry : entriesRes.value()) {
                QString entry = rawEntry;
                entry.replace(QLatin1Char('\\'), QLatin1Char('/'));
                const QString lower = entry.toLower();
                if (lower == expectedManifestLower) {
                    exactManifests.append(rawEntry);
                } else if (lower.endsWith(QLatin1String("_particles.txt"))) {
                    otherManifests.append(rawEntry);
                } else if (lower.endsWith(QLatin1String(".pcf"))) {
                    packedPcfs.append(rawEntry);
                }
            }

            otherManifests.sort(Qt::CaseInsensitive);
            packedPcfs.sort(Qt::CaseInsensitive);

            QStringList allManifests = exactManifests;
            allManifests.append(otherManifests);

            // 1. Parse particle manifest txt entries embedded inside the BSP PakFile
            for (const QString& manifestEntry : allManifests) {
                if (options.token.isCancelled()) {
                    return Core::Result<MapParticleScanResult>::cancelled(
                        QCoreApplication::translate("MapAssetScanner", "Map particle scan was cancelled"));
                }
                auto dataRes = archive.readEntry(manifestEntry);
                if (dataRes.isSuccess()) {
                    parseParticleManifestBytes(bytesToQByteArray(dataRes.value()), manifestEntry, seenPcfs, result);
                    result.manifestsParsed += 1;
                } else {
                    result.warnings.append(
                        QCoreApplication::translate("MapAssetScanner", "Failed to read embedded manifest '%1': %2")
                            .arg(manifestEntry, dataRes.message()));
                }
            }

            // 2. Also parse a sibling <map>_particles.txt next to the .bsp on disk if present
            const Core::Path::FilesystemPath siblingManifest =
                Core::Path::FilesystemPath(bspInfo.absolutePath())
                / QStringLiteral("%1_particles.txt").arg(mapStem);
            if (siblingManifest.exists() && siblingManifest.isFile()) {
                QFile file(siblingManifest.toString());
                if (file.open(QIODevice::ReadOnly)) {
                    parseParticleManifestBytes(file.readAll(), siblingManifest.fileName(), seenPcfs, result);
                    result.manifestsParsed += 1;
                }
            }

            // 3. Merge any custom .pcf files packed directly inside the BSP PakFile
            for (const QString& packedPcf : packedPcfs) {
                const QString norm = normalizeManifestPcfPath(packedPcf);
                if (!norm.isEmpty()) {
                    result.packedPcfCount += 1;
                    if (!seenPcfs.contains(norm)) {
                        seenPcfs.insert(norm);
                        result.pcfRelativePaths.append(norm);
                    }
                }
            }
        } else {
            // Fallback: still check sibling <map>_particles.txt on disk
            const Core::Path::FilesystemPath siblingManifest =
                Core::Path::FilesystemPath(bspInfo.absolutePath())
                / QStringLiteral("%1_particles.txt").arg(mapStem);
            if (siblingManifest.exists() && siblingManifest.isFile()) {
                QFile file(siblingManifest.toString());
                if (file.open(QIODevice::ReadOnly)) {
                    parseParticleManifestBytes(file.readAll(), siblingManifest.fileName(), seenPcfs, result);
                    result.manifestsParsed += 1;
                }
            }
        }

        return Core::Result<MapParticleScanResult>::success(std::move(result));
    }, guardCtx);
}

} // namespace Domain::Map
