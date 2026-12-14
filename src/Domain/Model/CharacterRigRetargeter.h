#pragma once

#include <QStringList>

#include "Core/Result/Result.h"
#include "Domain/Model/Cs2CharacterSkeletonLoader.h"
#include "Domain/Model/ModelConvertConfig.h"
#include "Domain/Model/ModelTypes.h"

namespace Domain::Model {

/**
 * @brief Detected Source 1 character skeleton family.
 */
enum class SourceRigKind : int {
    Unknown = 0,
    CsgoOfficial = 1,
    ValveBiped = 2,
};

/**
 * @brief Diagnostic summary produced by CharacterRigRetargeter::retarget().
 */
struct CharacterRigRetargetReport {
    SourceRigKind detectedRig = SourceRigKind::Unknown;
    CharacterRigMode appliedMode = CharacterRigMode::Off;
    bool retargeted = false;
    bool hadDualSkeletonDriverLayer = false;
    int mappedBoneCount = 0;
    int strippedDriverBoneCount = 0;
    int preservedCustomBoneCount = 0;
    int emittedConstraintCount = 0;
    int remappedJiggleBoneCount = 0;
    int retargetedCustomSequenceCount = 0;
    QStringList overriddenOfficialSequences;
    QStringList warnings;
};

/**
 * @brief Pure deterministic domain module that detects Source 1 character rigs
 *        (CS:GO official 83-bone & ValveBiped.Bip01, single- or dual-skeleton),
 *        aligns world space & orientation, and applies CS2 official 86-bone
 *        ConstraintDrive or DirectRebind retargeting.
 */
class CharacterRigRetargeter {
public:
    /**
     * @brief Auto-detects whether the model uses a recognized Source 1 character rig.
     */
    static SourceRigKind detectSourceRig(const ModelAsset& asset);

    /**
     * @brief Retargets a parsed Source 1 character ModelAsset in-place to the CS2 official
     *        86-bone skeleton using the requested CharacterRigMode.
     *
     * Non-character models (SourceRigKind::Unknown) are skipped gracefully with a warning
     * rather than failing, so mixed batches of props and characters succeed cleanly.
     */
    static Core::Result<CharacterRigRetargetReport> retarget(
        ModelAsset& asset,
        const Cs2OfficialSkeleton& officialSkeleton,
        CharacterRigMode mode);
};

} // namespace Domain::Model
