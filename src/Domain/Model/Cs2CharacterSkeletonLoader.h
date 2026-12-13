#pragma once

#include <QByteArrayView>
#include <QString>
#include <QStringList>
#include <QVector>

#include "Core/Async/CancellationToken.h"
#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"
#include "Domain/Model/ModelTypes.h"
#include "Domain/Package/PackArchivePool.h"

namespace Domain::Model {

/**
 * @brief Canonical CS2 official 86-bone character skeleton extracted from CS2 pak01_dir.vpk.
 */
struct Cs2OfficialSkeleton {
    QString sourceVmdlPath;
    QVector<ModelBone> bones;
    QVector<ModelBoneConstraint> constraints;
    QVector<ModelAnimGraph2Binding> animGraphs;
    QVector<ModelNmSkeletonBinding> nmSkeletons;

    bool isValid() const noexcept { return bones.size() == 86; }
};

/**
 * @brief Loads the canonical CS2 86-bone character skeleton and official Twist/Scapula
 *        constraints directly from CS2's game/csgo/pak01_dir.vpk (zero external FBX files).
 */
class Cs2CharacterSkeletonLoader {
public:
    /**
     * @brief Loads the official 86-bone CS2 skeleton from a CS2 game directory
     *        (accepts either <cs2>/game/csgo or <cs2>/game).
     */
    static Core::Result<Cs2OfficialSkeleton> loadFromCs2GameDir(
        const Core::Path::FilesystemPath& cs2GameDir,
        Domain::Package::PackArchivePool* archivePool = nullptr,
        const Core::Async::CancellationToken& token = {});

    /**
     * @brief Loads the official 86-bone CS2 skeleton from an explicit pak01_dir.vpk path.
     */
    static Core::Result<Cs2OfficialSkeleton> loadFromVpk(
        const Core::Path::FilesystemPath& pak01DirVpkPath,
        Domain::Package::PackArchivePool* archivePool = nullptr,
        const Core::Async::CancellationToken& token = {});

    /**
     * @brief Parses a compiled Source 2 .vmdl_c binary (KV3 Binary v5 DATA block,
     *        uncompressed or LZ4-compressed) and extracts the canonical 86-bone skeleton.
     */
    static Core::Result<Cs2OfficialSkeleton> parseVmdlC(
        QByteArrayView vmdlCBytes,
        const QString& sourceLabel = {});

    /**
     * @brief Returns the canonical 86 CS2 character bone names in topological order.
     */
    static const QStringList& canonicalBoneNames();

    /**
     * @brief Returns Valve's official CS2 character Twist/Point/Scapula bone constraints.
     */
    static QVector<ModelBoneConstraint> officialConstraints();

    /**
     * @brief Returns the standard CS2 character AnimGraph2 bindings
     *        ("", "worldmodel", "uimodel", "hudmodel").
     */
    static QVector<ModelAnimGraph2Binding> officialAnimGraphs();

    /**
     * @brief Returns the standard CS2 character NmSkeleton binding
     *        (worldmodel.vnmskel with doNotDiscardSkeletonBones = false).
     */
    static QVector<ModelNmSkeletonBinding> officialNmSkeletons();
};

} // namespace Domain::Model
