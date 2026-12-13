#pragma once

namespace Domain::Model {

/**
 * @brief Character rig retargeting mode for Source 1 player/NPC models.
 */
enum class CharacterRigMode : int {
    Off = 0,              // Keep original Source 1 skeleton and animations
    ConstraintDrive = 1,  // Drive original skeleton via CS2 official 86-bone constraints
    DirectRebind = 2,     // Rebind skin weights directly to CS2 official 86-bone skeleton
};

/**
 * @brief Conversion configuration for native Source 1 -> CS2 model import.
 */
struct ModelConvertConfig {
    bool importPhysics = true;
    bool importAnimations = true;
    bool importAllLods = false;
    bool highPrecisionTangentsAndUvs = false;
    bool preserveAllBones = true;
    CharacterRigMode characterRigMode = CharacterRigMode::Off;
};

} // namespace Domain::Model
