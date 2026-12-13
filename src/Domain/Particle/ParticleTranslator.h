#pragma once

#include "Core/Result/Result.h"
#include "Domain/Material/VmtDocument.h"
#include "Domain/Particle/PcfDocument.h"
#include "Domain/Particle/VpcfDocument.h"

#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QStringView>

#include <optional>

namespace Domain::Particle {

/**
 * @brief Configurable translation policies controlling CS2 material/lighting behavior.
 */
struct ParticleTranslatePolicy {
    bool allowDepthBlend = true;
    bool disableDiffuse = false;
};

/**
 * @brief Pre-resolved Source 1 particle material and target CS2 .vtex path(s).
 */
struct ResolvedParticleMaterial {
    QString sourceVmtRelPath;       // e.g. "materials/particle/smoke1/smoke1_additive.vmt"
    QString resolvedVtexRelPath;    // e.g. "materials/particle/smoke1/smoke1.vtex"
    QString resolvedVtex2RelPath;   // Optional second texture for $dualsequence / $basetexture2
    QString shaderLower;            // "spritecard", "unlitgeneric", "sprite", "refract", "subrect", "decalmodulate"
    std::optional<Domain::Material::VmtMaterial> parsedVmt;
    bool isNormalMap = false;       // true for Refract $normalmap
    bool found = false;
};

/**
 * @brief Pure in-memory input bundle for translating one Source 1 PCF system to CS2 vpcf66.
 */
struct ParticleTranslateInput {
    const PcfSystemDefinition* system = nullptr;
    ParticleTranslatePolicy policy;
    /// Normalized systemName (lowercase) -> target relative .vpcf path ("particles/.../foo.vpcf")
    const QHash<QString, QString>* systemVpcfPathMap = nullptr;
    /// Normalized material key (lowercase) -> resolved material & target .vtex path
    const QHash<QString, ResolvedParticleMaterial>* resolvedMaterials = nullptr;
    /// Set of normalized .vmdl paths available (CS2 native, existing addon, or converted)
    const QSet<QString>* availableModels = nullptr;
};

/**
 * @brief Translated CS2 vpcf66 (m_nBehaviorVersion = 12) KV3 tree and diagnostics.
 */
struct ParticleTranslateResult {
    Kv3Object vpcfRoot;
    QStringList warnings;
    int convertedOperators = 0;
    int skippedOperators = 0;
    int compensatedIssues = 0;
};

/**
 * @brief Pure in-memory Source 1 PCF -> CS2 vpcf66 (m_nBehaviorVersion = 12) translation engine.
 *
 * Performs zero disk I/O and zero external process calls. Directly emits modern CS2
 * vpcf66 definitions at m_nBehaviorVersion = 12 with all 6 semantic compensations:
 * 1. Dead single-write initializer bitmask elimination (replacing m_nFirstMultipleOverride_BackwardCompat)
 * 2. Trails/Ropes legacy VisibilityInputs sanitization (preventing bv>=11 zero-radius invisibility)
 * 3. Sprite m_nAnimationType normalization (preventing bv>=10 animation regressions)
 * 4. Never disabling renderers on $splinetype mismatch (warn only)
 * 5. Dropping m_flEmissionScale and normalizing PT_TYPE_CONTROL_POINT_RANGE
 * 6. Upgrading V1 path/parent ops to V2 and validating TwistAroundAxis non-zero CP usage
 */
class ParticleTranslator {
public:
    static Core::Result<ParticleTranslateResult> translate(const ParticleTranslateInput& input);

    /**
     * @brief Normalizes a raw Source 1 model path to single-prefix `models/<norm>.vmdl`.
     */
    static QString normalizeModelVmdlPath(QStringView rawModelPath);
};

} // namespace Domain::Particle
