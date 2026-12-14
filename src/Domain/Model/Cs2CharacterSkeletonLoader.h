#pragma once

#include <QString>
#include <QStringList>
#include <QStringView>
#include <QVector>

#include "Core/Async/CancellationToken.h"
#include "Core/Logging/TaskLoggingContext.h"
#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"
#include "Domain/Model/ModelTypes.h"

namespace Domain::Model {

/**
 * @brief Canonical CS2 official 86-bone character skeleton extracted via CS2's resourceinfo.exe.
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
 *        constraints by invoking CS2's official resourceinfo.exe (-b DATA -baremode)
 *        and parsing its standard text KV3 output.
 */
class Cs2CharacterSkeletonLoader {
public:
    /**
     * @brief Loads the official 86-bone CS2 skeleton from a CS2 installation root directory
     *        (containing game/bin/win64/resourceinfo.exe and game/csgo/gameinfo.gi).
     */
    static Core::Result<Cs2OfficialSkeleton> loadFromCs2BaseDir(
        const Core::Path::FilesystemPath& cs2BaseDir,
        const Core::Async::CancellationToken& token = {},
        Core::Logging::TaskLoggingContext* taskCtx = nullptr);

    /**
     * @brief Parses the text KV3 DATA block dumped by `resourceinfo.exe -b DATA -baremode`
     *        for an official CS2 agent .vmdl_c and extracts the canonical 86-bone skeleton.
     */
    static Core::Result<Cs2OfficialSkeleton> parseKv3DataText(
        QStringView kv3Text,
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
