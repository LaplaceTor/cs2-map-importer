#pragma once

#include <QString>
#include <QStringView>
#include <QVector>

#include <cstdint>

namespace Domain::Particle {

/**
 * @brief Authoritative CS2 particles.dll ParticleAttributeIndex_t channel IDs.
 *
 * Extracted from particles.dll!CParticleSystemMgr::InitAttributeTable.
 */
enum class ParticleAttributeId : int {
    Position = 0,
    LifeDuration = 1,
    PositionPrevious = 2,
    Radius = 3,
    Roll = 4,
    RollSpeed = 5,
    Color = 6,
    Alpha = 7,
    CreationTime = 8,
    SequenceNumber = 9,
    TrailLength = 10,
    ParticleId = 11,
    Yaw = 12,
    SequenceNumber2 = 13,
    HitboxIndex = 14,
    HitboxOffsetPosition = 15,
    AlphaAlternate = 16,
    ScratchVector = 17,
    ScratchFloat1 = 18,
    None = 19,
    Pitch = 20,
    Normal = 21,
    GlowRgb = 22,
    GlowAlpha = 23,
};

constexpr uint32_t particleAttributeBit(int attributeId) noexcept
{
    return (attributeId >= 0 && attributeId < 32 && attributeId != static_cast<int>(ParticleAttributeId::None))
        ? (1u << static_cast<uint32_t>(attributeId))
        : 0u;
}

constexpr uint32_t particleAttributeBit(ParticleAttributeId attributeId) noexcept
{
    return particleAttributeBit(static_cast<int>(attributeId));
}

/**
 * @brief Source 1 PCF operator slot hint used for disambiguating same-named operators.
 */
enum class ParticleSourceSlot : int {
    Renderer = 0,
    Operator = 1,
    Initializer = 2,
    Emitter = 3,
    Force = 4,
    Constraint = 5,
};

/**
 * @brief Target CS2 CParticleSystemDefinition array slot in vpcf66.
 */
enum class ParticleTargetSlot : int {
    PreEmissionOperator = 0,
    Emitter = 1,
    Initializer = 2,
    Operator = 3,
    ForceGenerator = 4,
    Constraint = 5,
    Renderer = 6,
    Unsupported = 7,
};

/**
 * @brief Classification of initializers for bv=12 dead-initializer bitmask elimination.
 */
enum class InitializerWriteKind : int {
    None = 0,
    SingleWriter = 1,
    Modifier = 2,
};

/**
 * @brief Conversion mode for a single mapped Source 1 DMX attribute -> CS2 KV3 field.
 */
enum class FieldValueKind : int {
    Auto = 0,
    FloatInput = 1,
    VecInput = 2,
    ColorRgb = 3,
    ColorRgba = 4,
    ParticleAttrField = 5,
    TransformFromCp = 6,
    PathParamField = 7,
    EndCapMode = 8,
    SetMethod = 9,
    CollisionMode = 10,
    TraceSet = 11,
    OrientationType = 12,
    ColorBlendMode = 13,
    IntToBool = 14,
    BoolToInt = 15,
    Skip = 16,
};

/**
 * @brief Specialized translation path for operators needing structural/semantic conversion.
 */
enum class OperatorSpecialKind : int {
    Standard = 0,
    InitFloatRandom = 1,
    InitFloatRemapScalar = 2,
    InitFloatRemapCpToScalar = 3,
    CreateWithinSphere = 4,
    CreateSequentialPath = 5,
    CreateFromCPs = 6,
    RenderSprites = 7,
    RenderTrails = 8,
    RenderRopes = 9,
    RenderModels = 10,
    RenderLights = 11,
    RenderScreenVelocityRotate = 12,
    RenderPoints = 13,
    ContinuousEmitter = 14,
    InstantaneousEmitter = 15,
    NoiseEmitter = 16,
    MaintainEmitter = 17,
    PositionLock = 18,
    LockToBone = 19,
    AttractToCP = 20,
    DistanceToTransform = 21,
    DistanceBetweenTransforms = 22,
    PercentageBetweenTransforms = 23,
    RemapTransformToVector = 24,
    RemapTransformOrientation = 25,
    RemapTransformVisibility = 26,
    RemapTransformToVelocity = 27,
    VelocityFromCP = 28,
    VelocityNoise = 29,
    RingWave = 30,
    PositionOffset = 31,
    TwistAroundAxis = 32,
    PlaceOnGround = 33,
    ConstrainDistanceToPath = 34,
    MaintainSequentialPath = 35,
    LockToSavedSequentialPath = 36,
    CreateAlongPath = 37,
    ControlpointLight = 38,
    NormalAlignToCP = 39,
    WorldTraceConstraint = 40,
    DistanceToCPInit = 41,
    RemapScalarToVector = 42,
    RemapSpeed = 43,
    RemapDotProduct = 44,
    SetSingleControlPointPosition = 45,
};

/**
 * @brief Single Source 1 DMX attribute -> CS2 KV3 field mapping entry.
 */
struct FieldMapping {
    QString s1AttrLower;
    QString cs2FieldName;
    FieldValueKind kind = FieldValueKind::Auto;
};

/**
 * @brief Complete CS2 vpcf66 mapping descriptor for one Source 1 operator functionName.
 */
struct OperatorDescriptor {
    QString canonicalName;
    QString cs2ClassName;
    ParticleTargetSlot targetSlot = ParticleTargetSlot::Unsupported;
    InitializerWriteKind initWriteKind = InitializerWriteKind::None;
    uint32_t defaultWrittenAttrMask = 0;
    QString outputFieldAttrLower;
    int defaultOutputField = static_cast<int>(ParticleAttributeId::None);
    OperatorSpecialKind specialKind = OperatorSpecialKind::Standard;
    QVector<FieldMapping> fields;
};

/**
 * @brief Authoritative CS2 particles.dll catalog for Source 1 PCF -> CS2 vpcf66 translation.
 *
 * Encapsulates:
 * - All 53 legacy Source 1 snake_case/renamed operator aliases (case-insensitive)
 * - All 49 CS2 CParticleFunctionPreEmission subclasses for m_PreEmissionOperators routing
 * - Complete ~113+ Source 1 operator descriptors verified against CS2 particles.dll Schema
 * - Common CParticleFunction base attribute mappings
 * - Single-write initializer attribute bitmask classifications
 */
class ParticleOperatorCatalog {
public:
    /**
     * @brief Normalizes a raw Source 1 functionName through the 53-entry legacy alias table.
     *
     * Lookup is case-insensitive. Returns the canonical Source 1 name if aliased,
     * otherwise returns the trimmed input string unchanged.
     */
    static QString resolveCanonicalName(QStringView rawFunctionName);

    /**
     * @brief Returns true if @p cs2ClassName inherits from CParticleFunctionPreEmission in particles.dll.
     */
    static bool isPreEmissionClass(QStringView cs2ClassName);

    /**
     * @brief Looks up the CS2 vpcf66 mapping descriptor for a Source 1 operator.
     *
     * Automatically resolves legacy aliases and handles operators whose name appears in
     * multiple Source 1 slots (e.g. "Remap Control Point to Scalar" in Initializers vs Operators).
     * Returns nullptr if the operator has no CS2 mapping.
     */
    static const OperatorDescriptor* findOperator(QStringView rawOrCanonicalName,
                                                  ParticleSourceSlot sourceSlot);

    /**
     * @brief Looks up a common CParticleFunction base attribute (fadein/out, oscillate, strength, endcap, notes).
     *
     * @param s1AttrNameLower Lowercase Source 1 DMX attribute name.
     * @return Pointer to the FieldMapping if recognized as a base attribute, otherwise nullptr.
     */
    static const FieldMapping* findCommonFunctionField(QStringView s1AttrNameLower);

    /**
     * @brief Converts a Source 1 end-cap integer state (-1, 0, 1) to CS2 ParticleEndcapMode_t string.
     */
    static QString endCapModeToString(int value);

    /**
     * @brief Converts a CS2 ParticleSetMethod_t integer to its enum string.
     */
    static QString setMethodToString(int value);

    /**
     * @brief Converts a Source 1 collision mode integer (-1..3) to CS2 ParticleCollisionMode_t string.
     */
    static QString collisionModeToString(int value);

    /**
     * @brief Converts a Source 1 trace set integer (0..3) to CS2 ParticleTraceSet_t string.
     */
    static QString traceSetToString(int value);

    /**
     * @brief Converts a Source 1 sprite orientation integer (0..5) to CS2 ParticleOrientationChoiceList_t string.
     */
    static QString orientationTypeToString(int value);

    /**
     * @brief Converts a Source 1 color blend mode integer (0..4) to CS2 ParticleColorBlendMode_t string.
     */
    static QString colorBlendModeToString(int value);
};

} // namespace Domain::Particle
