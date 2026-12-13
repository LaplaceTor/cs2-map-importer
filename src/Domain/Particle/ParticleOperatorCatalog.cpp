#include "Domain/Particle/ParticleOperatorCatalog.h"

#include <QHash>
#include <QSet>

#include <utility>

namespace Domain::Particle {

namespace {

using Attr = ParticleAttributeId;
using Slot = ParticleTargetSlot;
using WriteKind = InitializerWriteKind;
using ValKind = FieldValueKind;
using Special = OperatorSpecialKind;

constexpr uint32_t kPosMask = particleAttributeBit(Attr::Position) | particleAttributeBit(Attr::PositionPrevious);

const QHash<QString, QString>& legacyAliasTable()
{
    // All 53 legacy Source 1 operator aliases extracted from source1import.exe @ 0xf49100.
    static const QHash<QString, QString> kAliases = {
        {QStringLiteral("alpha_fade"), QStringLiteral("Alpha Fade and Decay")},
        {QStringLiteral("alpha_fade_in_random"), QStringLiteral("Alpha Fade In Random")},
        {QStringLiteral("alpha_fade_out_random"), QStringLiteral("Alpha Fade Out Random")},
        {QStringLiteral("basic_movement"), QStringLiteral("Movement Basic")},
        {QStringLiteral("color_fade"), QStringLiteral("Color Fade")},
        {QStringLiteral("controlpoint_light"), QStringLiteral("Color Light From Control Point")},
        {QStringLiteral("dampen movement relative to control point"), QStringLiteral("Movement Dampen Relative to Control Point")},
        {QStringLiteral("distance between control points scale"), QStringLiteral("Remap Distance Between Two Control Points to Scalar")},
        {QStringLiteral("distance to control points scale"), QStringLiteral("Remap Distance to Control Point to Scalar")},
        {QStringLiteral("lifespan_decay"), QStringLiteral("Lifespan Decay")},
        {QStringLiteral("lock to bone"), QStringLiteral("Movement Lock to Bone")},
        {QStringLiteral("postion_lock_to_controlpoint"), QStringLiteral("Movement Lock to Control Point")},
        {QStringLiteral("maintain position along path"), QStringLiteral("Movement Maintain Position Along Path")},
        {QStringLiteral("match particle velocities"), QStringLiteral("Movement Match Particle Velocities")},
        {QStringLiteral("max velocity"), QStringLiteral("Movement Max Velocity")},
        {QStringLiteral("noise"), QStringLiteral("Noise Scalar")},
        {QStringLiteral("vector noise"), QStringLiteral("Noise Vector")},
        {QStringLiteral("oscillate_scalar"), QStringLiteral("Oscillate Scalar")},
        {QStringLiteral("oscillate_vector"), QStringLiteral("Oscillate Vector")},
        {QStringLiteral("orient rotation to 2d direction"), QStringLiteral("Rotation Orient to 2D Direction")},
        {QStringLiteral("radius_scale"), QStringLiteral("Radius Scale")},
        {QStringLiteral("random cull"), QStringLiteral("Cull Random")},
        {QStringLiteral("remap_scalar"), QStringLiteral("Remap Scalar")},
        {QStringLiteral("rotation_movement"), QStringLiteral("Rotation Basic")},
        {QStringLiteral("rotation_spin"), QStringLiteral("Rotation Spin Roll")},
        {QStringLiteral("rotation_spin yaw"), QStringLiteral("Rotation Spin Yaw")},
        {QStringLiteral("alpha_random"), QStringLiteral("Alpha Random")},
        {QStringLiteral("color_random"), QStringLiteral("Color Random")},
        {QStringLiteral("create from parent particles"), QStringLiteral("Position From Parent Particles")},
        {QStringLiteral("create in hierarchy"), QStringLiteral("Position In CP Hierarchy")},
        {QStringLiteral("random position along path"), QStringLiteral("Position Along Path Random")},
        {QStringLiteral("random position on model"), QStringLiteral("Position on Model Random")},
        {QStringLiteral("sequential position along path"), QStringLiteral("Position Along Path Sequential")},
        {QStringLiteral("position_offset_random"), QStringLiteral("Position Modify Offset Random")},
        {QStringLiteral("position_warp_random"), QStringLiteral("Position Modify Warp Random")},
        {QStringLiteral("position_within_box"), QStringLiteral("Position Within Box Random")},
        {QStringLiteral("position_within_sphere"), QStringLiteral("Position Within Sphere Random")},
        {QStringLiteral("inherit velocity"), QStringLiteral("Velocity Inherit from Control Point")},
        {QStringLiteral("initial repulsion velocity"), QStringLiteral("Velocity Repulse from World")},
        {QStringLiteral("initial velocity noise"), QStringLiteral("Velocity Noise")},
        {QStringLiteral("initial scalar noise"), QStringLiteral("Remap Noise to Scalar")},
        {QStringLiteral("lifespan from distance to world"), QStringLiteral("Lifetime from Time to Impact")},
        {QStringLiteral("pre-age noise"), QStringLiteral("Lifetime Pre-Age Noise")},
        {QStringLiteral("lifetime_random"), QStringLiteral("Lifetime Random")},
        {QStringLiteral("radius_random"), QStringLiteral("Radius Random")},
        {QStringLiteral("random yaw"), QStringLiteral("Rotation Yaw Random")},
        {QStringLiteral("randomly flip yaw"), QStringLiteral("Rotation Yaw Flip Random")},
        {QStringLiteral("rotation_random"), QStringLiteral("Rotation Random")},
        {QStringLiteral("rotation_speed_random"), QStringLiteral("Rotation Speed Random")},
        {QStringLiteral("sequence_random"), QStringLiteral("Sequence Random")},
        {QStringLiteral("second_sequence_random"), QStringLiteral("Sequence Two Random")},
        {QStringLiteral("trail_length_random"), QStringLiteral("Trail Length Random")},
        {QStringLiteral("velocity_random"), QStringLiteral("Velocity Random")},
    };
    return kAliases;
}

const QSet<QString>& preEmissionClasses()
{
    // All 49 CS2 CParticleFunctionPreEmission subclasses verified from particles.dll Schema.
    static const QSet<QString> kClasses = {
        QStringLiteral("C_OP_ChooseRandomChildrenInGroup"),
        QStringLiteral("C_OP_ControlPointToRadialScreenSpace"),
        QStringLiteral("C_OP_DistanceBetweenCPsToCP"),
        QStringLiteral("C_OP_DriveCPFromGlobalSoundFloat"),
        QStringLiteral("C_OP_EnableChildrenFromParentParticleCount"),
        QStringLiteral("C_OP_ForceControlPointStub"),
        QStringLiteral("C_OP_HSVShiftToCP"),
        QStringLiteral("C_OP_LightningSnapshotGenerator"),
        QStringLiteral("C_OP_ModelSurfaceSnapshotGenerator"),
        QStringLiteral("C_OP_MultiSegmentDisplaySnapshotGenerator"),
        QStringLiteral("C_OP_PlayEndCapWhenFinished"),
        QStringLiteral("C_OP_QuantizeCPComponent"),
        QStringLiteral("C_OP_RampCPLinearRandom"),
        QStringLiteral("C_OP_RemapAverageHitboxSpeedtoCP"),
        QStringLiteral("C_OP_RemapAverageScalarValuetoCP"),
        QStringLiteral("C_OP_RemapBoundingVolumetoCP"),
        QStringLiteral("C_OP_RemapCPtoCP"),
        QStringLiteral("C_OP_RemapDotProductToCP"),
        QStringLiteral("C_OP_RemapExternalWindToCP"),
        QStringLiteral("C_OP_RemapModelVolumetoCP"),
        QStringLiteral("C_OP_RemapSpeedtoCP"),
        QStringLiteral("C_OP_RepeatedTriggerChildGroup"),
        QStringLiteral("C_OP_SelectivelyEnableChildren"),
        QStringLiteral("C_OP_SetCPOrientationToPointAtCP"),
        QStringLiteral("C_OP_SetControlPointFieldFromVectorExpression"),
        QStringLiteral("C_OP_SetControlPointFieldToScalarExpression"),
        QStringLiteral("C_OP_SetControlPointFieldToWater"),
        QStringLiteral("C_OP_SetControlPointFromObjectScale"),
        QStringLiteral("C_OP_SetControlPointOrientation"),
        QStringLiteral("C_OP_SetControlPointOrientationToCPVelocity"),
        QStringLiteral("C_OP_SetControlPointPositionToRandomActiveCP"),
        QStringLiteral("C_OP_SetControlPointPositionToTimeOfDayValue"),
        QStringLiteral("C_OP_SetControlPointPositions"),
        QStringLiteral("C_OP_SetControlPointRotation"),
        QStringLiteral("C_OP_SetControlPointToCPVelocity"),
        QStringLiteral("C_OP_SetControlPointToCenter"),
        QStringLiteral("C_OP_SetControlPointToHMD"),
        QStringLiteral("C_OP_SetControlPointToHand"),
        QStringLiteral("C_OP_SetControlPointToImpactPoint"),
        QStringLiteral("C_OP_SetControlPointToPlayer"),
        QStringLiteral("C_OP_SetControlPointToVectorExpression"),
        QStringLiteral("C_OP_SetControlPointToWaterSurface"),
        QStringLiteral("C_OP_SetGravityToCP"),
        QStringLiteral("C_OP_SetParentControlPointsToChildCP"),
        QStringLiteral("C_OP_SetRandomControlPointPosition"),
        QStringLiteral("C_OP_SetSimulationRate"),
        QStringLiteral("C_OP_SetSingleControlPointPosition"),
        QStringLiteral("C_OP_SetVariable"),
        QStringLiteral("C_OP_StopAfterCPDuration"),
    };
    return kClasses;
}

const QHash<QString, FieldMapping>& commonFunctionFieldTable()
{
    static const QHash<QString, FieldMapping> kCommon = {
        {QStringLiteral("operator start fadein"), {QStringLiteral("operator start fadein"), QStringLiteral("m_flOpStartFadeInTime"), ValKind::Auto}},
        {QStringLiteral("operator end fadein"), {QStringLiteral("operator end fadein"), QStringLiteral("m_flOpEndFadeInTime"), ValKind::Auto}},
        {QStringLiteral("operator start fadeout"), {QStringLiteral("operator start fadeout"), QStringLiteral("m_flOpStartFadeOutTime"), ValKind::Auto}},
        {QStringLiteral("operator end fadeout"), {QStringLiteral("operator end fadeout"), QStringLiteral("m_flOpEndFadeOutTime"), ValKind::Auto}},
        {QStringLiteral("operator fade oscillate"), {QStringLiteral("operator fade oscillate"), QStringLiteral("m_flOpFadeOscillatePeriod"), ValKind::Auto}},
        {QStringLiteral("operator strength"), {QStringLiteral("operator strength"), QStringLiteral("m_flOpStrength"), ValKind::FloatInput}},
        {QStringLiteral("operator end cap state"), {QStringLiteral("operator end cap state"), QStringLiteral("m_nOpEndCapState"), ValKind::EndCapMode}},
        {QStringLiteral("normalize fade times to endcap"), {QStringLiteral("normalize fade times to endcap"), QStringLiteral("m_bNormalizeToStopTime"), ValKind::Auto}},
        {QStringLiteral("operator fade time offset min"), {QStringLiteral("operator fade time offset min"), QStringLiteral("m_flOpTimeOffsetMin"), ValKind::Auto}},
        {QStringLiteral("operator fade time offset max"), {QStringLiteral("operator fade time offset max"), QStringLiteral("m_flOpTimeOffsetMax"), ValKind::Auto}},
        {QStringLiteral("operator fade time offset seed"), {QStringLiteral("operator fade time offset seed"), QStringLiteral("m_nOpTimeOffsetSeed"), ValKind::Auto}},
        {QStringLiteral("operator time offset min"), {QStringLiteral("operator time offset min"), QStringLiteral("m_flOpTimeOffsetMin"), ValKind::Auto}},
        {QStringLiteral("operator time offset max"), {QStringLiteral("operator time offset max"), QStringLiteral("m_flOpTimeOffsetMax"), ValKind::Auto}},
        {QStringLiteral("operator time offset seed"), {QStringLiteral("operator time offset seed"), QStringLiteral("m_nOpTimeOffsetSeed"), ValKind::Auto}},
        {QStringLiteral("operator fade time scale min"), {QStringLiteral("operator fade time scale min"), QStringLiteral("m_flOpTimeScaleMin"), ValKind::Auto}},
        {QStringLiteral("operator fade time scale max"), {QStringLiteral("operator fade time scale max"), QStringLiteral("m_flOpTimeScaleMax"), ValKind::Auto}},
        {QStringLiteral("operator fade time scale seed"), {QStringLiteral("operator fade time scale seed"), QStringLiteral("m_nOpTimeScaleSeed"), ValKind::Auto}},
        {QStringLiteral("operator time scale min"), {QStringLiteral("operator time scale min"), QStringLiteral("m_flOpTimeScaleMin"), ValKind::Auto}},
        {QStringLiteral("operator time scale max"), {QStringLiteral("operator time scale max"), QStringLiteral("m_flOpTimeScaleMax"), ValKind::Auto}},
        {QStringLiteral("operator time scale seed"), {QStringLiteral("operator time scale seed"), QStringLiteral("m_nOpTimeScaleSeed"), ValKind::Auto}},
        {QStringLiteral("operator help and notes"), {QStringLiteral("operator help and notes"), QStringLiteral("m_Notes"), ValKind::Auto}},
        {QStringLiteral("disable operator"), {QStringLiteral("disable operator"), QStringLiteral("m_bDisableOperator"), ValKind::Auto}},
    };
    return kCommon;
}

FieldMapping fm(const char* s1, const char* cs2, FieldValueKind kind = ValKind::Auto)
{
    return {QString::fromLatin1(s1), QString::fromLatin1(cs2), kind};
}

struct CatalogData {
    QHash<QString, OperatorDescriptor> generalMap;
    QHash<QString, OperatorDescriptor> initializerOverrides;
    QHash<QString, OperatorDescriptor> operatorOverrides;
};

void addOp(QHash<QString, OperatorDescriptor>& target,
           const char* canonical,
           const char* cs2Class,
           ParticleTargetSlot slot,
           InitializerWriteKind writeKind,
           uint32_t writtenMask,
           const char* outFieldAttr,
           int defaultOutField,
           OperatorSpecialKind special,
           QVector<FieldMapping> fields)
{
    OperatorDescriptor desc;
    desc.canonicalName = QString::fromLatin1(canonical);
    desc.cs2ClassName = QString::fromLatin1(cs2Class);
    desc.targetSlot = ParticleOperatorCatalog::isPreEmissionClass(desc.cs2ClassName)
        ? Slot::PreEmissionOperator
        : slot;
    desc.initWriteKind = writeKind;
    desc.defaultWrittenAttrMask = writtenMask;
    desc.outputFieldAttrLower = outFieldAttr ? QString::fromLatin1(outFieldAttr) : QString{};
    desc.defaultOutputField = defaultOutField;
    desc.specialKind = special;
    desc.fields = std::move(fields);
    target.insert(desc.canonicalName.toLower(), std::move(desc));
}

CatalogData buildCatalog()
{
    CatalogData data;
    auto& g = data.generalMap;
    auto& initOv = data.initializerOverrides;
    auto& opOv = data.operatorOverrides;

    // =========================================================================
    // RENDERERS (4 CS:GO + 3 Obsolete Auto-Upgrade/Downgrade)
    // =========================================================================
    addOp(g, "render_animated_sprites", "C_OP_RenderSprites", Slot::Renderer, WriteKind::None, 0, nullptr, 19, Special::RenderSprites, {
        fm("animation rate", "m_flAnimationRate"),
        fm("use animation rate as fps", "m_bAnimateInFPS"),
        fm("orientation_type", "m_nOrientationType", ValKind::OrientationType),
        fm("orientation control point", "m_nOrientationControlPoint"),
        fm("minimum visual screen size", "m_flMinSize"),
        fm("maximum visual screen size", "m_flMaxSize"),
        fm("screen size to start fading", "m_flStartFadeSize"),
        fm("screen size to fade away", "m_flEndFadeSize"),
        fm("start fade dot product of normal vs view", "m_flStartFadeDot"),
        fm("end fade dot product of normal vs view", "m_flEndFadeDot"),
    });

    addOp(g, "render_sprite_trail", "C_OP_RenderTrails", Slot::Renderer, WriteKind::None, 0, nullptr, 19, Special::RenderTrails, {
        fm("animation rate", "m_flAnimationRate"),
        fm("max length", "m_flMaxLength"),
        fm("min length", "m_flMinLength"),
        fm("ignore delta time", "m_bIgnoreDT"),
        fm("length fade in time", "m_flLengthFadeInTime"),
        fm("amount to scale trail length by", "m_flLengthScale", ValKind::FloatInput),
        fm("tail taper scale", "m_flRadiusTaper", ValKind::FloatInput),
        fm("head taper scale", "m_flRadiusHeadTaper", ValKind::FloatInput),
        fm("orientation_type", "m_nOrientationType", ValKind::OrientationType),
        fm("orientation control point", "m_nOrientationControlPoint"),
    });

    addOp(g, "render_rope", "C_OP_RenderRopes", Slot::Renderer, WriteKind::None, 0, nullptr, 19, Special::RenderRopes, {
        fm("subdivision_count", "m_nMinTesselation"),
        fm("texel_size", "m_flTextureVWorldSize"),
        fm("texture_scroll_rate", "m_flTextureVScrollRate"),
        fm("reverse point order", "m_bReverseOrder"),
        fm("closed loop", "m_bClosedLoop"),
        fm("orientation_type", "m_nOrientationType", ValKind::OrientationType),
        fm("draw as opaque", "m_bDrawAsOpaque"),
    });

    addOp(g, "Render models", "C_OP_RenderModels", Slot::Renderer, WriteKind::None, 0, nullptr, 19, Special::RenderModels, {
        fm("orient model z to normal", "m_bOrientZ"),
        fm("ignore normal", "m_bIgnoreNormal"),
        fm("center mesh", "m_bCenterOffset"),
        fm("model local offset", "m_vecLocalOffset"),
        fm("model local rotation (pitch/yaw/roll)", "m_vecLocalRotation"),
        fm("ignore radius", "m_bIgnoreRadius"),
        fm("animated", "m_bAnimated"),
        fm("animation rate", "m_flAnimationRate"),
        fm("scale animation rate", "m_bScaleAnimationRate"),
        fm("force looping animations", "m_bForceLoopingAnimation"),
        fm("animation rate scale field", "m_nAnimationScaleField", ValKind::ParticleAttrField),
        fm("animation sequence field", "m_nAnimationField", ValKind::ParticleAttrField),
        fm("skin number", "m_nSkin"),
        fm("bodygroup field", "m_nBodyGroupField", ValKind::ParticleAttrField),
        fm("submodel field", "m_nSubModelField", ValKind::ParticleAttrField),
        fm("suppress tinting of the model", "m_bSuppressTint"),
        fm("disable shadows", "m_bDisableShadows"),
    });

    addOp(g, "render_screen_velocity_rotate", "C_OP_RenderSprites", Slot::Renderer, WriteKind::None, 0, nullptr, 19, Special::RenderScreenVelocityRotate, {
        fm("animation rate", "m_flAnimationRate"),
        fm("use animation rate as fps", "m_bAnimateInFPS"),
    });

    addOp(g, "render_lights", "C_OP_RenderStandardLight", Slot::Renderer, WriteKind::None, 0, nullptr, 19, Special::RenderLights, {
        fm("intensity", "m_flIntensity", ValKind::FloatInput),
        fm("light radius multiplier", "m_flRadiusMultiplier", ValKind::FloatInput),
        fm("color blend", "m_vecColorScale", ValKind::VecInput),
        fm("cast shadows", "m_bCastShadows"),
    });

    addOp(g, "render_points", "C_OP_RenderSprites", Slot::Renderer, WriteKind::None, 0, nullptr, 19, Special::RenderPoints, {});

    // =========================================================================
    // EMITTERS (4)
    // =========================================================================
    addOp(g, "emit_continuously", "C_OP_ContinuousEmitter", Slot::Emitter, WriteKind::None, 0, nullptr, 19, Special::ContinuousEmitter, {
        fm("emission_duration", "m_flEmissionDuration", ValKind::FloatInput),
        fm("emission_start_time", "m_flStartTime", ValKind::FloatInput),
        fm("emission_rate", "m_flEmitRate", ValKind::FloatInput),
        fm("scale emission to used control points", "", ValKind::Skip),
        fm("limit per update", "m_nLimitPerUpdate"),
        fm("force emit on first update", "m_bForceEmitOnFirstUpdate"),
        fm("force emit on last update", "m_bForceEmitOnLastUpdate"),
    });

    addOp(g, "emit_instantaneously", "C_OP_InstantaneousEmitter", Slot::Emitter, WriteKind::None, 0, nullptr, 19, Special::InstantaneousEmitter, {
        fm("emission_start_time", "m_flStartTime", ValKind::FloatInput),
        fm("maximum emission per frame", "m_nMaxEmittedPerFrame"),
        fm("emission scale from parent particle count", "m_flParentParticleScale", ValKind::FloatInput),
    });

    addOp(g, "emit noise", "C_OP_NoiseEmitter", Slot::Emitter, WriteKind::None, 0, nullptr, 19, Special::NoiseEmitter, {
        fm("emission_duration", "m_flEmissionDuration"),
        fm("emission_start_time", "m_flStartTime"),
        fm("emission minimum", "m_flOutputMin"),
        fm("emission maximum", "m_flOutputMax"),
        fm("scale emission to used control points", "", ValKind::Skip),
        fm("emission count scale control point", "m_nScaleControlPoint"),
        fm("emission count scale control point field", "m_nScaleControlPointField"),
        fm("world noise scale control point", "m_nWorldNoisePoint"),
        fm("absolute value", "m_bAbsVal"),
        fm("invert absolute value", "m_bAbsValInv"),
        fm("time coordinate offset", "m_flOffset"),
        fm("time noise coordinate scale", "m_flNoiseScale"),
        fm("world spatial noise coordinate scale", "m_flWorldNoiseScale"),
        fm("spatial coordinate offset", "m_vecOffsetLoc"),
        fm("world time noise coordinate scale", "m_flWorldTimeScale"),
    });

    addOp(g, "emit to maintain count", "C_OP_MaintainEmitter", Slot::Emitter, WriteKind::None, 0, nullptr, 19, Special::MaintainEmitter, {
        fm("count to maintain", "m_nParticlesToMaintain", ValKind::FloatInput),
        fm("emission_start_time", "m_flStartTime", ValKind::FloatInput),
        fm("emission_duration", "m_flEmissionDuration", ValKind::FloatInput),
        fm("emission rate", "m_flEmissionRate"),
        fm("group emission times for new particles", "m_bEmitInstantaneously"),
        fm("perform final emit on stop", "m_bFinalEmitOnStop"),
        fm("total count scale", "m_flScale"),
    });

    // =========================================================================
    // INITIALIZERS (43 CS:GO + 3 L4D2 + Extra)
    // =========================================================================
    addOp(g, "Lifetime Random", "C_INIT_InitFloat", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::LifeDuration), nullptr, static_cast<int>(Attr::LifeDuration),
          Special::InitFloatRandom, {});

    addOp(g, "Alpha Random", "C_INIT_InitFloat", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::Alpha), nullptr, static_cast<int>(Attr::Alpha),
          Special::InitFloatRandom, {});

    addOp(g, "Radius Random", "C_INIT_InitFloat", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::Radius), nullptr, static_cast<int>(Attr::Radius),
          Special::InitFloatRandom, {});

    addOp(g, "Rotation Random", "C_INIT_InitFloat", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::Roll), nullptr, static_cast<int>(Attr::Roll),
          Special::InitFloatRandom, {});

    addOp(g, "Rotation Speed Random", "C_INIT_InitFloat", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::RollSpeed), nullptr, static_cast<int>(Attr::RollSpeed),
          Special::InitFloatRandom, {});

    addOp(g, "Rotation Yaw Random", "C_INIT_InitFloat", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::Yaw), nullptr, static_cast<int>(Attr::Yaw),
          Special::InitFloatRandom, {});

    addOp(g, "Trail Length Random", "C_INIT_InitFloat", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::TrailLength), nullptr, static_cast<int>(Attr::TrailLength),
          Special::InitFloatRandom, {});

    addOp(g, "Scalar Random", "C_INIT_InitFloat", Slot::Initializer, WriteKind::SingleWriter,
          0, "output field", static_cast<int>(Attr::Radius),
          Special::InitFloatRandom, {});

    addOp(g, "Remap Initial Scalar", "C_INIT_InitFloat", Slot::Initializer, WriteKind::Modifier,
          0, "output field", static_cast<int>(Attr::Radius),
          Special::InitFloatRemapScalar, {});

    // Disambiguated: "Remap Control Point to Scalar" in Initializers vs Operators!
    addOp(initOv, "Remap Control Point to Scalar", "C_INIT_InitFloat", Slot::Initializer, WriteKind::Modifier,
          0, "output field", static_cast<int>(Attr::Radius),
          Special::InitFloatRemapCpToScalar, {});

    addOp(g, "Color Random", "C_INIT_RandomColor", Slot::Initializer, WriteKind::SingleWriter,
          0, "output field", static_cast<int>(Attr::Color), Special::Standard, {
        fm("color1", "m_ColorMin", ValKind::ColorRgba),
        fm("color2", "m_ColorMax", ValKind::ColorRgba),
        fm("tint clamp min", "m_TintMin", ValKind::ColorRgba),
        fm("tint clamp max", "m_TintMax", ValKind::ColorRgba),
        fm("tint_perc", "m_flTintPerc"),
        fm("tint perc", "m_flTintPerc"),
        fm("tint control point", "m_nTintCP"),
        fm("tint update movement threshold", "m_flUpdateThreshold"),
        fm("light amplification amount", "m_flLightAmplification"),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("tint blend mode", "m_nTintBlendMode", ValKind::ColorBlendMode),
    });

    addOp(g, "Color Lit Per Particle", "C_INIT_ColorLitPerParticle", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::Color), nullptr, static_cast<int>(Attr::Color), Special::Standard, {
        fm("color1", "m_ColorMin", ValKind::ColorRgba),
        fm("color2", "m_ColorMax", ValKind::ColorRgba),
        fm("tint clamp min", "m_TintMin", ValKind::ColorRgba),
        fm("tint clamp max", "m_TintMax", ValKind::ColorRgba),
        fm("light bias", "m_flTintPerc"),
        fm("light amplification amount", "m_flLightAmplification"),
        fm("tint blend mode", "m_nTintBlendMode", ValKind::ColorBlendMode),
    });

    addOp(g, "Position Within Sphere Random", "C_INIT_CreateWithinSphereTransform", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::CreateWithinSphere, {
        fm("distance_min", "m_fRadiusMin", ValKind::FloatInput),
        fm("distance_max", "m_fRadiusMax", ValKind::FloatInput),
        fm("distance_bias", "m_vecDistanceBias", ValKind::VecInput),
        fm("distance_bias_absolute_value", "m_vecDistanceBiasAbs"),
        fm("bias in local system", "m_bLocalCoords"),
        fm("speed_min", "m_fSpeedMin", ValKind::FloatInput),
        fm("speed_max", "m_fSpeedMax", ValKind::FloatInput),
        fm("speed_random_exponent", "m_fSpeedRandExp"),
        fm("speed_in_local_coordinate_system_min", "m_LocalCoordinateSystemSpeedMin", ValKind::VecInput),
        fm("speed_in_local_coordinate_system_max", "m_LocalCoordinateSystemSpeedMax", ValKind::VecInput),
    });

    addOp(g, "Position Within Box Random", "C_INIT_CreateWithinBox", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::Standard, {
        fm("min", "m_vecMin", ValKind::VecInput),
        fm("max", "m_vecMax", ValKind::VecInput),
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
        fm("use local space", "m_bLocalSpace"),
    });

    addOp(g, "Sequence Random", "C_INIT_RandomSequence", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::SequenceNumber), nullptr, static_cast<int>(Attr::SequenceNumber), Special::Standard, {
        fm("sequence_min", "m_nSequenceMin"),
        fm("sequence_max", "m_nSequenceMax"),
        fm("sequence min", "m_nSequenceMin"),
        fm("sequence max", "m_nSequenceMax"),
        fm("shuffle", "m_bShuffle"),
        fm("linear", "m_bLinear"),
    });

    addOp(g, "Sequence Two Random", "C_INIT_RandomSecondSequence", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::SequenceNumber2), nullptr, static_cast<int>(Attr::SequenceNumber2), Special::Standard, {
        fm("sequence_min", "m_nSequenceMin"),
        fm("sequence_max", "m_nSequenceMax"),
        fm("sequence min", "m_nSequenceMin"),
        fm("sequence max", "m_nSequenceMax"),
    });

    addOp(g, "Position Modify Offset Random", "C_INIT_PositionOffset", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::PositionOffset, {
        fm("offset min", "m_OffsetMin", ValKind::VecInput),
        fm("offset max", "m_OffsetMax", ValKind::VecInput),
        fm("offset in local space 0/1", "m_bLocalCoords"),
        fm("offset proportional to radius 0/1", "m_bProportional"),
    });

    addOp(g, "Rotation Yaw Flip Random", "C_INIT_RandomYawFlip", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("flip percentage", "m_flPercent"),
    });

    addOp(g, "Velocity Noise", "C_INIT_InitialVelocityNoise", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::VelocityNoise, {
        fm("output minimum", "m_vecOutputMin", ValKind::VecInput),
        fm("output maximum", "m_vecOutputMax", ValKind::VecInput),
        fm("time noise coordinate scale", "m_flNoiseScale", ValKind::FloatInput),
        fm("spatial noise coordinate scale", "m_flNoiseScaleLoc", ValKind::FloatInput),
        fm("time coordinate offset", "m_flOffset", ValKind::FloatInput),
        fm("spatial coordinate offset", "m_vecOffsetLoc", ValKind::VecInput),
        fm("absolute value", "m_vecAbsVal"),
        fm("invert abs value", "m_vecAbsValInv"),
        fm("apply velocity in local space (0/1)", "m_bLocalSpace"),
        fm("ignore delta time", "m_bIgnoreDt"),
    });

    addOp(g, "Lifetime From Sequence", "C_INIT_SequenceLifeTime", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::LifeDuration), nullptr, static_cast<int>(Attr::LifeDuration), Special::Standard, {
        fm("frames per second", "m_flFramerate"),
    });

    addOp(g, "Remap Noise to Scalar", "C_INIT_CreationNoise", Slot::Initializer, WriteKind::SingleWriter,
          0, "output field", static_cast<int>(Attr::Radius), Special::Standard, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("time noise coordinate scale", "m_flNoiseScale"),
        fm("spatial noise coordinate scale", "m_flNoiseScaleLoc"),
        fm("time coordinate offset", "m_flOffset"),
        fm("spatial coordinate offset", "m_vecOffsetLoc"),
        fm("world time noise coordinate scale", "m_flWorldTimeScale"),
        fm("absolute value", "m_bAbsVal"),
        fm("invert absolute value", "m_bAbsValInv"),
    });

    addOp(g, "Position Modify Warp Random", "C_INIT_PositionWarp", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("warp min", "m_vecWarpMin", ValKind::VecInput),
        fm("warp max", "m_vecWarpMax", ValKind::VecInput),
        fm("warp transition time (treats min/max as start/end sizes)", "m_flWarpTime"),
        fm("warp transition start time", "m_flWarpStartTime"),
        fm("warp scale control point number", "m_nScaleControlPointNumber"),
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
        fm("radius scale component", "m_nRadiusComponent"),
        fm("previous position scale", "m_flPrevPosScale"),
        fm("reverse warp (0/1)", "m_bInvertWarp"),
        fm("use particle count instead of time", "m_bUseCount"),
    });

    addOp(g, "Cull relative to Ray Trace Environment", "C_INIT_RtEnvCull", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("cull normal", "m_vecTestNormal"),
        fm("test direction", "m_vecTestDir"),
        fm("cull on miss", "m_bCullOnMiss"),
        fm("ray trace environment name", "m_RtEnvName"),
        fm("use velocity for test direction", "m_bUseVelocity"),
        fm("velocity test adjust lifespan", "m_bLifeAdjust"),
        fm("ray trace environment cp", "m_nRTEnvCP"),
        fm("rt env control point component", "m_nComponent"),
    });

    addOp(g, "Position Along Ring", "C_INIT_RingWave", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::RingWave, {
        fm("initial radius", "m_flInitialRadius", ValKind::FloatInput),
        fm("thickness", "m_flThickness", ValKind::FloatInput),
        fm("min initial speed", "m_flInitialSpeedMin", ValKind::FloatInput),
        fm("max initial speed", "m_flInitialSpeedMax", ValKind::FloatInput),
        fm("even distribution", "m_bEvenDistribution"),
        fm("even distribution count", "m_flParticlesPerOrbit", ValKind::FloatInput),
        fm("xy velocity only", "m_bXYVelocityOnly"),
        fm("roll", "m_flRoll", ValKind::FloatInput),
        fm("pitch", "m_flPitch", ValKind::FloatInput),
        fm("yaw", "m_flYaw", ValKind::FloatInput),
    });

    addOp(g, "Remap Initial Distance to Control Point to Scalar", "C_INIT_DistanceToCPInit", Slot::Initializer, WriteKind::Modifier,
          0, "output field", static_cast<int>(Attr::Radius), Special::DistanceToCPInit, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("distance minimum", "m_flInputMin", ValKind::FloatInput),
        fm("distance maximum", "m_flInputMax", ValKind::FloatInput),
        fm("output minimum", "m_flOutputMin", ValKind::FloatInput),
        fm("output maximum", "m_flOutputMax", ValKind::FloatInput),
        fm("control point", "m_nStartCP"),
        fm("ensure line of sight", "m_bLOS"),
        fm("los collision group", "m_CollisionGroupName"),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("maximum trace length", "m_flMaxTraceLength"),
        fm("los failure scalar", "m_flLOSScale"),
        fm("only active within specified distance", "m_bActiveRange"),
        fm("distance component scale", "m_vecDistanceScale"),
        fm("remap bias", "m_flRemapBias"),
    });

    addOp(g, "Velocity Random", "C_INIT_VelocityRandom", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
        fm("random_speed_min", "m_fSpeedMin", ValKind::FloatInput),
        fm("random_speed_max", "m_fSpeedMax", ValKind::FloatInput),
        fm("random speed min", "m_fSpeedMin", ValKind::FloatInput),
        fm("random speed max", "m_fSpeedMax", ValKind::FloatInput),
        fm("speed_in_local_coordinate_system_min", "m_LocalCoordinateSystemSpeedMin", ValKind::VecInput),
        fm("speed_in_local_coordinate_system_max", "m_LocalCoordinateSystemSpeedMax", ValKind::VecInput),
        fm("ignore delta time (rendertrails)", "m_bIgnoreDT"),
    });

    addOp(g, "Remap Scalar to Vector", "C_INIT_RemapScalarToVector", Slot::Initializer, WriteKind::Modifier,
          0, "output field", static_cast<int>(Attr::Position), Special::RemapScalarToVector, {
        fm("input field", "m_nFieldInput", ValKind::ParticleAttrField),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("input minimum", "m_flInputMin"),
        fm("input maximum", "m_flInputMax"),
        fm("output minimum", "m_vecOutputMin"),
        fm("output maximum", "m_vecOutputMax"),
        fm("emitter lifetime start time (seconds)", "m_flStartTime"),
        fm("emitter lifetime end time (seconds)", "m_flEndTime"),
        fm("use local system", "m_bLocalCoords"),
        fm("control point number", "m_nControlPointNumber"),
        fm("remap bias", "m_flRemapBias"),
    });

    addOp(g, "Lifetime Pre-Age Noise", "C_INIT_AgeNoise", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("start age minimum", "m_flAgeMin"),
        fm("start age maximum", "m_flAgeMax"),
        fm("time noise coordinate scale", "m_flNoiseScale"),
        fm("spatial noise coordinate scale", "m_flNoiseScaleLoc"),
        fm("time coordinate offset", "m_flOffset"),
        fm("spatial coordinate offset", "m_vecOffsetLoc"),
        fm("absolute value", "m_bAbsVal"),
        fm("invert absolute value", "m_bAbsValInv"),
    });

    addOp(g, "Position From Parent Particles", "C_INIT_CreateFromParentParticles", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::Standard, {
        fm("inherited velocity scale", "m_flVelocityScale"),
        fm("particle increment amount", "m_flIncrement"),
        fm("random parent particle distribution", "m_bRandomDistribution"),
        fm("random seed", "m_nRandomSeed"),
        fm("sub frame interpolation", "m_bSubFrame"),
        fm("set rope segment id", "m_bSetRopeSegmentID"),
    });

    addOp(g, "Position Along Path Sequential", "C_INIT_CreateSequentialPathV2", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::CreateSequentialPath, {
        fm("maximum distance", "m_fMaxDistance", ValKind::FloatInput),
        fm("particles to map from start to end", "m_flNumToAssign", ValKind::FloatInput),
        fm("restart behavior (0 = bounce, 1 = loop )", "m_bLoop"),
        fm("restart behavior (0 = bounce, 1 = loop)", "m_bLoop"),
        fm("use sequential cp pairs between start and end point", "m_bCPPairs"),
        fm("save offset", "m_bSaveOffset"),
    });

    addOp(g, "Lifetime from Time to Impact", "C_INIT_LifespanFromVelocity", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("bias distance", "m_vecComponentScale"),
        fm("trace offset", "m_flTraceOffset"),
        fm("maximum trace length", "m_flMaxTraceLength"),
        fm("trace recycle tolerance", "m_flTraceTolerance"),
        fm("maximum points to cache", "m_nMaxPlanes"),
        fm("trace collision group", "m_CollisionGroupName"),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("collide with water", "m_bIncludeWater"),
    });

    addOp(g, "Position Modify Place On Ground", "C_INIT_PositionPlaceOnGround", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::PlaceOnGround, {
        fm("offset", "m_flOffset", ValKind::FloatInput),
        fm("max trace length", "m_flMaxTraceLength", ValKind::FloatInput),
        fm("collision group", "m_CollisionGroupName"),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("include water", "m_bIncludeWater"),
        fm("set normal", "m_bSetNormal"),
        fm("trace direction", "m_vecTraceDir"),
    });

    addOp(g, "Position from Parent Cache", "C_INIT_CreateFromPlaneCache", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::Standard, {
        fm("local offset min", "m_vecOffsetMin"),
        fm("local offset max", "m_vecOffsetMax"),
        fm("set normal", "m_bUseNormal"),
    });

    addOp(g, "Move Particles Between 2 Control Points", "C_INIT_MoveBetweenPoints", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("minimum speed", "m_flSpeedMin", ValKind::FloatInput),
        fm("maximum speed", "m_flSpeedMax", ValKind::FloatInput),
        fm("end spread", "m_flEndSpread", ValKind::FloatInput),
        fm("start offset", "m_flStartOffset", ValKind::FloatInput),
        fm("end offset", "m_flEndOffset", ValKind::FloatInput),
        fm("end control point", "m_nEndControlPointNumber"),
        fm("end control point number", "m_nEndControlPointNumber"),
        fm("bias lifetime by trail length", "m_bTrailBias"),
    });

    addOp(g, "Position on Model Random", "C_INIT_CreateOnModel", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::Standard, {
        fm("control_point_number", "m_transformInput", ValKind::TransformFromCp),
        fm("control point number", "m_transformInput", ValKind::TransformFromCp),
        fm("direction bias", "m_vecDirectionBias", ValKind::VecInput),
        fm("force to be inside model", "m_nForceInModel"),
        fm("bias box distribution by volume", "m_bScaleToVolume"),
        fm("even distribution within boxes", "m_bEvenDistribution"),
        fm("desired hitbox", "m_nDesiredHitbox", ValKind::FloatInput),
        fm("hitbox scale", "m_vecHitBoxScale", ValKind::VecInput),
        fm("inherited velocity scale", "m_flBoneVelocity"),
        fm("maximum inherited velocity", "m_flMaxBoneVelocity"),
        fm("hitbox set", "m_HitboxSetName"),
        fm("bias in local space", "m_bLocalCoords"),
        fm("use bones instead of hitboxes", "m_bUseBones"),
        fm("use renderable meshes instead of hitboxes", "m_bUseMesh"),
        fm("hitbox shell thickness", "m_flShellSize", ValKind::FloatInput),
    });

    addOp(g, "Velocity Repulse from World", "C_INIT_InitialRepulsionVelocity", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("collision group", "m_CollisionGroupName"),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("minimum velocity", "m_vecOutputMin"),
        fm("maximum velocity", "m_vecOutputMax"),
        fm("control_point_number", "m_nControlPointNumber"),
        fm("control point number", "m_nControlPointNumber"),
        fm("per particle world collision tests", "m_bPerParticle"),
        fm("offset instead of accelerate", "m_bTranslate"),
        fm("offset proportional to radius 0/1", "m_bProportional"),
        fm("trace length", "m_flTraceLength"),
        fm("use radius for per particle trace length", "m_bPerParticleTR"),
        fm("inherit from parent", "m_bInherit"),
        fm("control points to broadcast to children (n + 1)", "m_nChildCP"),
        fm("child group id to affect", "m_nChildGroupID"),
    });

    addOp(g, "Velocity Set from Control Point", "C_INIT_VelocityFromCP", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::VelocityFromCP, {
        fm("velocity scale", "m_flVelocityScale"),
        fm("direction only", "m_bDirectionOnly"),
    });

    addOp(g, "Velocity Inherit from Control Point", "C_INIT_InheritVelocity", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
        fm("velocity scale", "m_flVelocityScale"),
    });

    addOp(g, "Position In CP Hierarchy", "C_INIT_CreateFromCPs", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::CreateFromCPs, {
        fm("control point increment amount", "m_nIncrement"),
        fm("starting control point", "m_nMinCP"),
        fm("ending control point", "m_nMaxCP"),
    });

    // L4D2 & Extra Initializers
    addOp(g, "Normal Align to CP", "C_INIT_NormalAlignToCP", Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::Normal), nullptr, static_cast<int>(Attr::Normal), Special::NormalAlignToCP, {
        fm("control point axis", "m_nControlPointAxis"),
    });

    addOp(g, "Position Along Path Random", "C_INIT_CreateAlongPath", Slot::Initializer, WriteKind::SingleWriter,
          kPosMask, nullptr, static_cast<int>(Attr::Position), Special::CreateAlongPath, {
        fm("maximum distance", "m_fMaxDistance"),
        fm("position t value", "m_fT"),
        fm("randomly select sequential cp pairs between start and end points", "m_bUseRandomCPs"),
        fm("save offset", "m_bSaveOffset"),
    });

    addOp(g, "Normal Modify Offset Random", "C_INIT_NormalOffset", Slot::Initializer, WriteKind::Modifier,
          0, nullptr, 19, Special::Standard, {
        fm("offset min", "m_OffsetMin"),
        fm("offset max", "m_OffsetMax"),
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
        fm("offset in local space 0/1", "m_bLocalCoords"),
        fm("normalize output 0/1", "m_bNormalize"),
    });

    addOp(g, "Add Vector to Vector", "C_INIT_AddVectorToVector", Slot::Initializer, WriteKind::Modifier,
          0, "output field", static_cast<int>(Attr::Position), Special::Standard, {
        fm("component scale factor", "m_vecScale"),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("input field", "m_nFieldInput", ValKind::ParticleAttrField),
        fm("random offset min", "m_vOffsetMin"),
        fm("random offset max", "m_vOffsetMax"),
    });

    addOp(g, "Remap Initial Visibility Scalar", "C_INIT_RemapInitialVisibilityScalar", Slot::Initializer, WriteKind::Modifier,
          0, "output field", static_cast<int>(Attr::Radius), Special::Standard, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("visibility minimum", "m_flInputMin"),
        fm("visibility maximum", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
    });

    addOp(initOv, "Remap Control Point to Vector", "C_INIT_RemapTransformToVector", Slot::Initializer, WriteKind::SingleWriter,
          0, "output field", static_cast<int>(Attr::Position), Special::RemapTransformToVector, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("input minimum", "m_vInputMin"),
        fm("input maximum", "m_vInputMax"),
        fm("output minimum", "m_vOutputMin"),
        fm("output maximum", "m_vOutputMax"),
        fm("emitter lifetime start time (seconds)", "m_flStartTime"),
        fm("emitter lifetime end time (seconds)", "m_flEndTime"),
        fm("offset position", "m_bOffset"),
        fm("accelerate position", "m_bAccelerate"),
        fm("remap bias", "m_flRemapBias"),
    });

    addOp(initOv, "Remap Control Point Orientation to Rotation", "C_INIT_RemapTransformOrientationToRotations",
          Slot::Initializer, WriteKind::SingleWriter,
          particleAttributeBit(Attr::Roll) | particleAttributeBit(Attr::Yaw) | particleAttributeBit(Attr::Pitch),
          nullptr, static_cast<int>(Attr::Roll), Special::RemapTransformOrientation, {
        fm("offset pitch/yaw/roll", "m_vecRotation"),
        fm("use quaternions internally", "m_bUseQuat"),
        fm("write normal instead of rotation", "m_bWriteNormal"),
    });

    // =========================================================================
    // OPERATORS (44 CS:GO + L4D2 + V2/Transform/PreEmission)
    // =========================================================================
    addOp(g, "Movement Basic", "C_OP_BasicMovement", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("gravity", "m_Gravity", ValKind::VecInput),
        fm("drag", "m_fDrag", ValKind::FloatInput),
        fm("max constraint passes", "m_nMaxConstraintPasses"),
    });

    addOp(g, "Lifespan Decay", "C_OP_Decay", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("reduce rope popping on decay", "m_bRopeDecay"),
        fm("force preserving particle order", "m_bForcePreserveParticleOrder"),
    });

    addOp(g, "Alpha Fade Out Random", "C_OP_FadeOut", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("fade out time min", "m_flFadeOutTimeMin"),
        fm("fade out time max", "m_flFadeOutTimeMax"),
        fm("fade out time exponent", "m_flFadeOutTimeExp"),
        fm("fade bias", "m_flFadeBias"),
        fm("proportional 0/1", "m_bProportional"),
        fm("ease in and out", "m_bEaseInAndOut"),
    });

    addOp(g, "Radius Scale", "C_OP_InterpolateRadius", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("start_time", "m_flStartTime"),
        fm("start time", "m_flStartTime"),
        fm("end_time", "m_flEndTime"),
        fm("end time", "m_flEndTime"),
        fm("radius_start_scale", "m_flStartScale"),
        fm("radius start scale", "m_flStartScale"),
        fm("radius_end_scale", "m_flEndScale"),
        fm("radius end scale", "m_flEndScale"),
        fm("ease_in_and_out", "m_bEaseInAndOut"),
        fm("ease in and out", "m_bEaseInAndOut"),
        fm("scale_bias", "m_flBias"),
        fm("scale bias", "m_flBias"),
    });

    addOp(g, "Alpha Fade In Random", "C_OP_FadeIn", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("fade in time min", "m_flFadeInTimeMin"),
        fm("fade in time max", "m_flFadeInTimeMax"),
        fm("fade in time exponent", "m_flFadeInTimeExp"),
        fm("proportional 0/1", "m_bProportional"),
    });

    addOp(g, "Oscillate Scalar", "C_OP_OscillateScalar", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("oscillation rate min", "m_RateMin"),
        fm("oscillation rate max", "m_RateMax"),
        fm("oscillation frequency min", "m_FrequencyMin"),
        fm("oscillation frequency max", "m_FrequencyMax"),
        fm("oscillation field", "m_nField", ValKind::ParticleAttrField),
        fm("proportional 0/1", "m_bProportional"),
        fm("start/end proportional", "m_bProportionalOp"),
        fm("start time min", "m_flStartTime_min"),
        fm("start time max", "m_flStartTime_max"),
        fm("end time min", "m_flEndTime_min"),
        fm("end time max", "m_flEndTime_max"),
        fm("oscillation multiplier", "m_flOscMult"),
        fm("oscillation start phase", "m_flOscAdd"),
    });

    addOp(g, "Oscillate Scalar Simple", "C_OP_OscillateScalarSimple", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("oscillation rate", "m_Rate"),
        fm("oscillation frequency", "m_Frequency"),
        fm("oscillation field", "m_nField", ValKind::ParticleAttrField),
        fm("oscillation multiplier", "m_flOscMult"),
        fm("oscillation start phase", "m_flOscAdd"),
    });

    addOp(g, "Rotation Spin Roll", "C_OP_Spin", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("spin_rate_degrees", "m_nSpinRateDegrees"),
        fm("spin rate degrees", "m_nSpinRateDegrees"),
        fm("spin_rate_min", "m_nSpinRateMinDegrees"),
        fm("spin rate min", "m_nSpinRateMinDegrees"),
        fm("spin_stop_time", "m_fSpinRateStopTime"),
        fm("spin stop time", "m_fSpinRateStopTime"),
    });

    addOp(g, "Color Fade", "C_OP_ColorInterpolate", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("color_fade", "m_ColorFade", ValKind::ColorRgba),
        fm("color fade", "m_ColorFade", ValKind::ColorRgba),
        fm("fade_start_time", "m_flFadeStartTime"),
        fm("fade start time", "m_flFadeStartTime"),
        fm("fade_end_time", "m_flFadeEndTime"),
        fm("fade end time", "m_flFadeEndTime"),
        fm("ease_in_and_out", "m_bEaseInOut"),
        fm("ease in and out", "m_bEaseInOut"),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
    });

    addOp(g, "Movement Lock to Control Point", "C_OP_PositionLock", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::PositionLock, {
        fm("start_fadeout_min", "m_flStartTime_min"),
        fm("start fadeout min", "m_flStartTime_min"),
        fm("start_fadeout_max", "m_flStartTime_max"),
        fm("start fadeout max", "m_flStartTime_max"),
        fm("start_fadeout_exp", "m_flStartTime_exp"),
        fm("start fadeout exponent", "m_flStartTime_exp"),
        fm("end_fadeout_min", "m_flEndTime_min"),
        fm("end fadeout min", "m_flEndTime_min"),
        fm("end_fadeout_max", "m_flEndTime_max"),
        fm("end fadeout max", "m_flEndTime_max"),
        fm("end_fadeout_exp", "m_flEndTime_exp"),
        fm("end fadeout exponent", "m_flEndTime_exp"),
        fm("distance fade range", "m_flRange"),
        fm("distance fade bias", "m_flRangeBias", ValKind::FloatInput),
        fm("instant jump threshold", "m_flJumpThreshold"),
        fm("previous position scale", "m_flPrevPosScale"),
        fm("lock rotation", "m_bLockRot"),
        fm("component scale", "m_vecScale", ValKind::VecInput),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("output field prev", "m_nFieldOutputPrev", ValKind::ParticleAttrField),
    });

    addOp(g, "Alpha Fade and Decay", "C_OP_FadeAndKill", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("start_fade_in_time", "m_flStartFadeInTime"),
        fm("start fade in time", "m_flStartFadeInTime"),
        fm("end_fade_in_time", "m_flEndFadeInTime"),
        fm("end fade in time", "m_flEndFadeInTime"),
        fm("start_fade_out_time", "m_flStartFadeOutTime"),
        fm("start fade out time", "m_flStartFadeOutTime"),
        fm("end_fade_out_time", "m_flEndFadeOutTime"),
        fm("end fade out time", "m_flEndFadeOutTime"),
        fm("start_alpha", "m_flStartAlpha"),
        fm("start alpha", "m_flStartAlpha"),
        fm("end_alpha", "m_flEndAlpha"),
        fm("end alpha", "m_flEndAlpha"),
        fm("force preserving particle order", "m_bForcePreserveParticleOrder"),
    });

    addOp(g, "Alpha Fade and Decay for Tracers", "C_OP_FadeAndKillForTracers", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("start_fade_in_time", "m_flStartFadeInTime"),
        fm("start fade in time", "m_flStartFadeInTime"),
        fm("end_fade_in_time", "m_flEndFadeInTime"),
        fm("end fade in time", "m_flEndFadeInTime"),
        fm("start_fade_out_time", "m_flStartFadeOutTime"),
        fm("start fade out time", "m_flStartFadeOutTime"),
        fm("end_fade_out_time", "m_flEndFadeOutTime"),
        fm("end fade out time", "m_flEndFadeOutTime"),
        fm("start_alpha", "m_flStartAlpha"),
        fm("start alpha", "m_flStartAlpha"),
        fm("end_alpha", "m_flEndAlpha"),
        fm("end alpha", "m_flEndAlpha"),
    });

    addOp(g, "Oscillate Vector", "C_OP_OscillateVector", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("oscillation rate min", "m_RateMin"),
        fm("oscillation rate max", "m_RateMax"),
        fm("oscillation frequency min", "m_FrequencyMin"),
        fm("oscillation frequency max", "m_FrequencyMax"),
        fm("oscillation field", "m_nField", ValKind::ParticleAttrField),
        fm("proportional 0/1", "m_bProportional"),
        fm("start/end proportional", "m_bProportionalOp"),
        fm("offset instead of accelerate position", "m_bOffset"),
        fm("start time min", "m_flStartTime_min"),
        fm("start time max", "m_flStartTime_max"),
        fm("end time min", "m_flEndTime_min"),
        fm("end time max", "m_flEndTime_max"),
        fm("oscillation multiplier", "m_flOscMult", ValKind::FloatInput),
        fm("oscillation start phase", "m_flOscAdd", ValKind::FloatInput),
        fm("rate scale", "m_flRateScale", ValKind::FloatInput),
    });

    addOp(g, "Oscillate Vector Simple", "C_OP_OscillateVectorSimple", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("oscillation rate", "m_Rate"),
        fm("oscillation frequency", "m_Frequency"),
        fm("oscillation field", "m_nField", ValKind::ParticleAttrField),
        fm("oscillation multiplier", "m_flOscMult"),
        fm("oscillation start phase", "m_flOscAdd"),
        fm("offset instead of accelerate position", "m_bOffset"),
    });

    addOp(g, "Rotation Basic", "C_OP_SpinUpdate", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {});

    addOp(g, "Set Control Point Positions", "C_OP_SetControlPointPositions", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("set positions in world space", "m_bUseWorldLocation"),
        fm("inherit cp orientation", "m_bOrient"),
        fm("only set position once", "m_bSetOnce"),
        fm("first control point number", "m_nCP1"),
        fm("second control point number", "m_nCP2"),
        fm("third control point number", "m_nCP3"),
        fm("fourth control point number", "m_nCP4"),
        fm("first control point location", "m_vecCP1Pos"),
        fm("second control point location", "m_vecCP2Pos"),
        fm("third control point location", "m_vecCP3Pos"),
        fm("fourth control point location", "m_vecCP4Pos"),
        fm("control point to offset positions from", "m_nHeadLocation"),
    });

    addOp(g, "Alpha Fade Out Simple", "C_OP_FadeOutSimple", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("proportional fade out time", "m_flFadeOutTime"),
        fm("alpha field", "m_nFieldOutput", ValKind::ParticleAttrField),
    });

    addOp(g, "Alpha Fade In Simple", "C_OP_FadeInSimple", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("proportional fade in time", "m_flFadeInTime"),
        fm("alpha field", "m_nFieldOutput", ValKind::ParticleAttrField),
    });

    addOp(g, "Lifespan Minimum Velocity Decay", "C_OP_VelocityDecay", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("minimum velocity", "m_flMinVelocity"),
    });

    addOp(g, "Remap Distance to Control Point to Scalar", "C_OP_DistanceToTransform", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::DistanceToTransform, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("distance minimum", "m_flInputMin", ValKind::FloatInput),
        fm("distance maximum", "m_flInputMax", ValKind::FloatInput),
        fm("output minimum", "m_flOutputMin", ValKind::FloatInput),
        fm("output maximum", "m_flOutputMax", ValKind::FloatInput),
        fm("ensure line of sight", "m_bLOS"),
        fm("los collision group", "m_CollisionGroupName"),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("maximum trace length", "m_flMaxTraceLength"),
        fm("los failure scalar", "m_flLOSScale"),
        fm("only active within specified distance", "m_bActiveRange"),
        fm("output is additive", "m_bAdditive"),
        fm("component scale", "m_vecComponentScale", ValKind::VecInput),
    });

    addOp(g, "Movement Dampen Relative to Control Point", "C_OP_DampenToCP", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control_point_number", "m_nControlPointNumber"),
        fm("control point number", "m_nControlPointNumber"),
        fm("falloff range", "m_flRange"),
        fm("dampen scale", "m_flScale"),
    });

    addOp(opOv, "Remap Control Point to Scalar", "C_OP_RemapCPtoScalar", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("input control point number", "m_nCPInput"),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("input field 0-2 x/y/z", "m_nField"),
        fm("input minimum", "m_flInputMin"),
        fm("input maximum", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("emitter lifetime start time (seconds)", "m_flStartTime"),
        fm("emitter lifetime end time (seconds)", "m_flEndTime"),
        fm("interpolation", "m_flInterpRate"),
    });

    addOp(g, "Set Control Point To Particles' Center", "C_OP_SetControlPointToCenter", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control point number to set", "m_nCP1"),
        fm("center offset", "m_vecCP1Pos"),
        fm("use average particle position", "m_bUseAvgParticlePos"),
    });

    addOp(g, "Cull when crossing plane", "C_OP_PlaneCull", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control point for point on plane", "m_nPlaneControlPoint"),
        fm("plane normal", "m_vecPlaneDirection"),
        fm("use local space", "m_bLocalSpace"),
        fm("cull plane offset", "m_flPlaneOffset"),
    });

    addOp(g, "Cull when crossing sphere", "C_OP_DistanceCull", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control point", "m_nControlPoint"),
        fm("control point offset", "m_vecPointOffset"),
        fm("cull distance", "m_flDistance"),
        fm("cull inside instead of outside", "m_bCullInside"),
        fm("attribute to test", "m_nAttribute", ValKind::ParticleAttrField),
    });

    addOp(g, "Color Light From Control Point", "C_OP_ControlpointLight", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::ControlpointLight, {
        fm("initial color bias", "m_flScale"),
        fm("compute normals from control points", "m_bUseNormal"),
        fm("half-lambert normals", "m_bUseHLambert"),
        fm("clamp minimum light value to initial color", "m_bClampLowerRange"),
        fm("clamp maximum light value to initial color", "m_bClampUpperRange"),
        fm("light 1 control point", "m_nControlPoint1"),
        fm("light 2 control point", "m_nControlPoint2"),
        fm("light 3 control point", "m_nControlPoint3"),
        fm("light 4 control point", "m_nControlPoint4"),
        fm("light 1 control point offset", "m_vecCPOffset1"),
        fm("light 2 control point offset", "m_vecCPOffset2"),
        fm("light 3 control point offset", "m_vecCPOffset3"),
        fm("light 4 control point offset", "m_vecCPOffset4"),
        fm("light 1 50% distance", "m_LightFiftyDist1"),
        fm("light 1 0% distance", "m_LightZeroDist1"),
        fm("light 2 50% distance", "m_LightFiftyDist2"),
        fm("light 2 0% distance", "m_LightZeroDist2"),
        fm("light 3 50% distance", "m_LightFiftyDist3"),
        fm("light 3 0% distance", "m_LightZeroDist3"),
        fm("light 4 50% distance", "m_LightFiftyDist4"),
        fm("light 4 0% distance", "m_LightZeroDist4"),
        fm("light 1 color", "m_LightColor1", ValKind::ColorRgba),
        fm("light 2 color", "m_LightColor2", ValKind::ColorRgba),
        fm("light 3 color", "m_LightColor3", ValKind::ColorRgba),
        fm("light 4 color", "m_LightColor4", ValKind::ColorRgba),
        fm("light 1 type 0=point 1=spot", "m_bLightType1"),
        fm("light 2 type 0=point 1=spot", "m_bLightType2"),
        fm("light 3 type 0=point 1=spot", "m_bLightType3"),
        fm("light 4 type 0=point 1=spot", "m_bLightType4"),
        fm("light 1 dynamic light", "m_bLightDynamic1"),
        fm("light 2 dynamic light", "m_bLightDynamic2"),
        fm("light 3 dynamic light", "m_bLightDynamic3"),
        fm("light 4 dynamic light", "m_bLightDynamic4"),
    });

    addOp(opOv, "Remap Control Point to Vector", "C_OP_RemapCPtoVector", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("input control point number", "m_nCPInput"),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("local space control point", "m_nLocalSpaceCP"),
        fm("input minimum", "m_vInputMin"),
        fm("input maximum", "m_vInputMax"),
        fm("output minimum", "m_vOutputMin"),
        fm("output maximum", "m_vOutputMax"),
        fm("emitter lifetime start time (seconds)", "m_flStartTime"),
        fm("emitter lifetime end time (seconds)", "m_flEndTime"),
        fm("interpolation", "m_flInterpRate"),
        fm("offset position", "m_bOffset"),
        fm("accelerate position", "m_bAccelerate"),
    });

    addOp(g, "Set child control points from particle positions", "C_OP_SetChildControlPoints", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("group id to affect", "m_nChildGroupID"),
        fm("first control point to set", "m_nFirstControlPoint"),
        fm("# of control points to set", "m_nNumControlPoints"),
        fm("first particle to copy", "m_nFirstSourcePoint", ValKind::FloatInput),
        fm("start as last particle", "m_bReverse"),
        fm("set orientation", "m_bSetOrientation"),
    });

    addOp(g, "Movement Max Velocity", "C_OP_MaxVelocity", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("maximum velocity", "m_flMaxVelocity"),
        fm("minimum velocity", "m_flMinVelocity"),
    });

    addOp(g, "Ramp Scalar Linear Random", "C_OP_RampScalarLinear", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("ramp rate min", "m_RateMin"),
        fm("ramp rate max", "m_RateMax"),
        fm("start time min", "m_flStartTime_min"),
        fm("start time max", "m_flStartTime_max"),
        fm("end time min", "m_flEndTime_min"),
        fm("end time max", "m_flEndTime_max"),
        fm("ramp field", "m_nField", ValKind::ParticleAttrField),
        fm("start/end proportional", "m_bProportionalOp"),
    });

    addOp(g, "Ramp Scalar Linear Simple", "C_OP_RampScalarLinearSimple", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("ramp rate", "m_Rate"),
        fm("start time", "m_flStartTime"),
        fm("end time", "m_flEndTime"),
        fm("ramp field", "m_nField", ValKind::ParticleAttrField),
    });

    addOp(g, "Ramp Scalar Spline", "C_OP_RampScalarSpline", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("ramp rate min", "m_RateMin"),
        fm("ramp rate max", "m_RateMax"),
        fm("start time min", "m_flStartTime_min"),
        fm("start time max", "m_flStartTime_max"),
        fm("end time min", "m_flEndTime_min"),
        fm("end time max", "m_flEndTime_max"),
        fm("bias", "m_flBias"),
        fm("ramp field", "m_nField", ValKind::ParticleAttrField),
        fm("start/end proportional", "m_bProportionalOp"),
        fm("ease out", "m_bEaseOut"),
    });

    addOp(g, "Ramp Scalar Spline Simple", "C_OP_RampScalarSplineSimple", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("ramp rate", "m_Rate"),
        fm("start time", "m_flStartTime"),
        fm("end time", "m_flEndTime"),
        fm("ramp field", "m_nField", ValKind::ParticleAttrField),
        fm("ease out", "m_bEaseOut"),
    });

    addOp(g, "Rotation Spin Yaw", "C_OP_SpinYaw", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("yaw_rate_degrees", "m_nSpinRateDegrees"),
        fm("spin rate degrees", "m_nSpinRateDegrees"),
        fm("spin_rate_degrees", "m_nSpinRateDegrees"),
        fm("yaw_rate_min", "m_nSpinRateMinDegrees"),
        fm("spin rate min", "m_nSpinRateMinDegrees"),
        fm("yaw_stop_time", "m_fSpinRateStopTime"),
        fm("spin stop time", "m_fSpinRateStopTime"),
    });

    addOp(g, "Rotation Orient Relative to CP", "C_OP_Orient2DRelToCP", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("rotation offset", "m_flRotOffset"),
        fm("spin strength", "m_flSpinStrength"),
        fm("control point", "m_nCP"),
        fm("rotation field", "m_nFieldOutput", ValKind::ParticleAttrField),
    });

    addOp(g, "Rotation Orient to 2D Direction", "C_OP_Orient2DRelToCP", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("rotation offset", "m_flRotOffset"),
        fm("spin strength", "m_flSpinStrength"),
        fm("control point", "m_nCP"),
        fm("rotation field", "m_nFieldOutput", ValKind::ParticleAttrField),
    });

    addOp(g, "Movement Lock to Bone", "C_OP_LockToBone", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::LockToBone, {
        fm("lifetime fade start", "m_flLifeTimeFadeStart"),
        fm("lifetime fade end", "m_flLifeTimeFadeEnd"),
        fm("instant jump threshold", "m_flJumpThreshold"),
        fm("previous position scale", "m_flPrevPosScale"),
        fm("hitbox set", "m_HitboxSetName"),
        fm("rigid lock", "m_bRigid"),
        fm("use bones instead of hitboxes", "m_bUseBones"),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("output field prev", "m_nFieldOutputPrev", ValKind::ParticleAttrField),
    });

    addOp(g, "Set Control Point to Impact Point", "C_OP_SetControlPointToImpactPoint", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control point to set", "m_nCPOut"),
        fm("control point to trace from", "m_nCPIn"),
        fm("trace update rate", "m_flUpdateRate"),
        fm("max trace length", "m_flTraceLength", ValKind::FloatInput),
        fm("offset start point amount", "m_flStartOffset"),
        fm("offset end point amount", "m_flOffset"),
        fm("trace direction override", "m_vecTraceDir"),
        fm("trace collision group", "m_CollisionGroupName"),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("set to trace endpoint if no collision", "m_bSetToEndpoint"),
        fm("include water", "m_bIncludeWater"),
    });

    addOp(g, "Cull Random", "C_OP_Cull", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("cull percentage", "m_flCullPerc"),
        fm("cull start time", "m_flCullStart"),
        fm("cull end time", "m_flCullEnd"),
        fm("cull time exponent", "m_flCullExp"),
    });

    addOp(g, "Movement Place On Ground", "C_OP_MovementPlaceOnGround", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::PlaceOnGround, {
        fm("offset", "m_flOffset", ValKind::FloatInput),
        fm("max trace length", "m_flMaxTraceLength"),
        fm("cp movement tolerance", "m_flTolerance"),
        fm("trace offset", "m_flTraceOffset"),
        fm("interpolation rate", "m_flLerpRate"),
        fm("collision group", "m_CollisionGroupName"),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("reference cp 1", "m_nRefCP1"),
        fm("reference cp 2", "m_nRefCP2"),
        fm("include water", "m_bIncludeWater"),
        fm("set normal", "m_bSetNormal"),
        fm("treat offset as scalar of particle radius", "m_bScaleOffset"),
    });

    addOp(g, "Remap Scalar", "C_OP_RemapScalar", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("input field", "m_nFieldInput", ValKind::ParticleAttrField),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("input minimum", "m_flInputMin"),
        fm("input maximum", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("use old code", "m_bOldCode"),
    });

    addOp(g, "Noise Scalar", "C_OP_Noise", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("noise coordinate scale", "m_fl4NoiseScale"),
        fm("additive", "m_bAdditive"),
        fm("noise animation time scale", "m_flNoiseAnimationTimeScale"),
    });

    addOp(g, "Noise Vector", "C_OP_VectorNoise", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("output minimum", "m_vecOutputMin"),
        fm("output maximum", "m_vecOutputMax"),
        fm("noise coordinate scale", "m_fl4NoiseScale"),
        fm("additive", "m_bAdditive"),
        fm("offset instead of accelerate position", "m_bOffset"),
        fm("noise animation time scale", "m_flNoiseAnimationTimeScale"),
    });

    addOp(g, "Remap Speed to Scalar", "C_OP_RemapSpeed", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::RemapSpeed, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("input minimum", "m_flInputMin"),
        fm("input maximum", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("ignore delta time", "m_bIgnoreDelta"),
    });

    addOp(g, "Movement Match Particle Velocities", "C_OP_VelocityMatchingForce", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("direction matching strength", "m_flDirScale"),
        fm("speed matching strength", "m_flSpdScale"),
        fm("neighbor distance", "m_flNeighborDistance"),
        fm("facing strength falloff", "m_flFacingStrength"),
        fm("use aabb", "m_bUseAABB"),
        fm("control point to broadcast speed and direction to", "m_nCPBroadcast"),
    });

    addOp(g, "Lifespan Maintain Count Decay", "C_OP_DecayMaintainCount", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("count to maintain", "m_nParticlesToMaintain"),
        fm("decay delay", "m_flDecayDelay"),
        fm("decay on lifespan", "m_bLifespanDecay"),
        fm("total count scale", "m_flScale", ValKind::FloatInput),
        fm("kill newest instead of oldest", "m_bKillNewest"),
    });

    addOp(g, "Remap Dot Product to Scalar", "C_OP_RemapDotProductToScalar", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::RemapDotProduct, {
        fm("first input control point", "m_nInputCP1"),
        fm("second input control point", "m_nInputCP2"),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("input minimum (-1 to 1)", "m_flInputMin"),
        fm("input maximum (-1 to 1)", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("use particle velocity for first input", "m_bUseParticleVelocity"),
        fm("only active within specified input range", "m_bActiveRange"),
        fm("use particle normal for first input", "m_bUseParticleNormal"),
    });

    addOp(g, "Remap Distance Between Two Control Points to Scalar", "C_OP_DistanceBetweenTransforms", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::DistanceBetweenTransforms, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("distance minimum", "m_flInputMin", ValKind::FloatInput),
        fm("distance maximum", "m_flInputMax", ValKind::FloatInput),
        fm("output minimum", "m_flOutputMin", ValKind::FloatInput),
        fm("output maximum", "m_flOutputMax", ValKind::FloatInput),
        fm("maximum trace length", "m_flMaxTraceLength"),
        fm("los failure scalar", "m_flLOSScale"),
        fm("los collision group", "m_CollisionGroupName"),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("ensure line of sight", "m_bLOS"),
    });

    addOp(g, "Clamp Scalar", "C_OP_ClampScalar", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("output minimum", "m_flOutputMin", ValKind::FloatInput),
        fm("output maximum", "m_flOutputMax", ValKind::FloatInput),
    });

    addOp(g, "Movement Maintain Position Along Path", "C_OP_MaintainSequentialPath", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::MaintainSequentialPath, {
        fm("maximum distance", "m_fMaxDistance"),
        fm("particles to map from start to end", "m_flNumToAssign"),
        fm("cohesion strength", "m_flCohesionStrength"),
        fm("control point movement tolerance", "m_flTolerance"),
        fm("restart behavior (0 = bounce, 1 = loop )", "m_bLoop"),
        fm("use existing particle count", "m_bUseParticleCount"),
    });

    addOp(g, "Remap CP Speed to CP", "C_OP_RemapSpeedtoCP", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("input control point", "m_nInControlPointNumber"),
        fm("output control point", "m_nOutControlPointNumber"),
        fm("output field 0-2 x/y/z", "m_nField"),
        fm("input minimum", "m_flInputMin"),
        fm("input maximum", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("use delta of velocity instead of constant speed", "m_bUseDeltaV"),
    });

    // L4D2, V2 & Transform Operators
    addOp(g, "Set Control Point To Player", "C_OP_SetControlPointToPlayer", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control point number", "m_nCP1"),
        fm("control point offset", "m_vecCP1Pos"),
        fm("use eye orientation", "m_bOrientToEyes"),
        fm("position to get", "m_nPosition"),
    });

    addOp(g, "Normal Lock to Control Point", "C_OP_NormalLock", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
    });

    addOp(g, "Movement Lock to Saved Position Along Path", "C_OP_LockToSavedSequentialPathV2", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::LockToSavedSequentialPath, {
        fm("start fade time", "m_flFadeStart"),
        fm("end fade time", "m_flFadeEnd"),
        fm("use sequential cp pairs between start and end point", "m_bCPPairs"),
    });

    addOp(g, "Inherit Attribute from Parent Particles", "C_OP_InheritFromParentParticlesV2", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("scale", "m_flScale"),
        fm("inherited field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("particle increment amount", "m_nIncrement"),
        fm("sub-sample parent particles", "m_bSubSample"),
        fm("random parent particle distribution", "m_bRandomDistribution"),
        fm("start at last parent particle in reverse", "m_bReverse"),
    });

    addOp(opOv, "Remap Control Point Orientation to Rotation", "C_OP_RemapTransformOrientationToRotations", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::RemapTransformOrientation, {
        fm("offset pitch/yaw/roll", "m_vecRotation"),
        fm("use quaternians internally", "m_bUseQuat"),
        fm("use quaternions internally", "m_bUseQuat"),
        fm("write normal instead of rotation", "m_bWriteNormal"),
    });

    addOp(g, "Remap Control Point Orientation to Yaw", "C_OP_RemapTransformOrientationToYaw", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::RemapTransformOrientation, {
        fm("rotation field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("rotation offset", "m_flRotOffset"),
        fm("spin strength", "m_flSpinStrength"),
    });

    addOp(g, "Remap Control Point Visibility to Scalar", "C_OP_RemapTransformVisibilityToScalar", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::RemapTransformVisibility, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("cp visibility minimum", "m_flInputMin"),
        fm("cp visibility maximum", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("visibility radius", "m_flRadius"),
    });

    addOp(g, "Remap Control Point Visibility to Vector", "C_OP_RemapTransformVisibilityToVector", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::RemapTransformVisibility, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("cp visibility minimum", "m_flInputMin"),
        fm("cp visibility maximum", "m_flInputMax"),
        fm("output minimum", "m_vecOutputMin"),
        fm("output maximum", "m_vecOutputMax"),
        fm("visibility radius", "m_flRadius"),
    });

    addOp(g, "Remap Control Point to Velocity", "C_OP_RemapTransformToVelocity", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::RemapTransformToVelocity, {});

    addOp(g, "Percentage Between Two Control Points", "C_OP_PercentageBetweenTransforms", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::PercentageBetweenTransforms, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("percentage minimum", "m_flInputMin"),
        fm("percentage maximum", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("only active within input range", "m_bActiveRange"),
        fm("treat distance between points as radius", "m_bRadialCheck"),
    });

    addOp(g, "Percentage Between Two Control Points Vector", "C_OP_PercentageBetweenTransformsVector", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::PercentageBetweenTransforms, {
        fm("output field", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("percentage minimum", "m_flInputMin"),
        fm("percentage maximum", "m_flInputMax"),
        fm("output minimum", "m_vecOutputMin"),
        fm("output maximum", "m_vecOutputMax"),
        fm("only active within input range", "m_bActiveRange"),
        fm("treat distance between points as radius", "m_bRadialCheck"),
    });

    addOp(g, "Alpha Decay", "C_OP_AlphaDecay", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("minimum alpha", "m_flMinAlpha"),
    });

    addOp(g, "Radius Decay", "C_OP_RadiusDecay", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("minimum radius", "m_flMinRadius"),
    });

    addOp(g, "Set Control Point Rotation", "C_OP_SetControlPointRotation", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("rotation axis", "m_vecRotAxis", ValKind::VecInput),
        fm("rotation rate", "m_flRotRate", ValKind::FloatInput),
        fm("control point", "m_nCP"),
        fm("local space control point", "m_nLocalCP"),
    });

    addOp(g, "Set Control Point Orientation", "C_OP_SetControlPointOrientation", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("set orientation in world space", "m_bUseWorldLocation"),
        fm("randomize", "m_bRandomize"),
        fm("only set orientation once", "m_bSetOnce"),
        fm("control point number", "m_nCP"),
        fm("control point to offset orientation from", "m_nHeadLocation"),
        fm("pitch yaw roll", "m_vecRotation"),
        fm("pitch yaw roll max", "m_vecRotationB"),
        fm("interpolation", "m_flInterpolation", ValKind::FloatInput),
    });

    addOp(g, "Set Single Control Point Position", "C_OP_SetSingleControlPointPosition", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::SetSingleControlPointPosition, {
        fm("only set position once", "m_bSetOnce"),
        fm("control point number", "m_nCP1"),
        fm("control point location", "m_vecCP1Pos", ValKind::VecInput),
    });

    addOp(g, "Set Random Control Point Position", "C_OP_SetRandomControlPointPosition", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("set positions in world space", "m_bUseWorldLocation"),
        fm("inherit cp orientation", "m_bOrient"),
        fm("control point number", "m_nCP1"),
        fm("control point to offset positions from", "m_nHeadLocation"),
        fm("re-randomize rate (-1 for once only)", "m_flReRandomRate", ValKind::FloatInput),
        fm("control point min", "m_vecCPMinPos"),
        fm("control point max", "m_vecCPMaxPos"),
        fm("interpolation", "m_flInterpolation", ValKind::FloatInput),
    });

    addOp(g, "Remap CP to CP", "C_OP_RemapCPtoCP", Slot::PreEmissionOperator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("input control point number", "m_nInputControlPoint"),
        fm("output control point number", "m_nOutputControlPoint"),
        fm("input field", "m_nInputField"),
        fm("output field", "m_nOutputField"),
        fm("input minimum", "m_flInputMin"),
        fm("input maximum", "m_flInputMax"),
        fm("output minimum", "m_flOutputMin"),
        fm("output maximum", "m_flOutputMax"),
        fm("use the derivative", "m_bDerivative"),
        fm("interpolation", "m_flInterpRate"),
    });

    addOp(g, "Movement Rotate Particle Around Axis", "C_OP_MovementRotateParticleAroundAxis", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("rotation axis", "m_vecRotAxis"),
        fm("rotation rate", "m_flRotRate"),
        fm("control point number", "m_TransformInput", ValKind::TransformFromCp),
        fm("control_point_number", "m_TransformInput", ValKind::TransformFromCp),
        fm("use local space", "m_bLocalSpace"),
    });

    addOp(g, "Movement Loop Inside Sphere", "C_OP_MovementLoopInsideSphere", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control point", "m_nCP"),
        fm("distance maximum", "m_flDistance"),
        fm("component scale", "m_vecScale"),
        fm("distance squared output attribute", "m_nDistSqrAttr", ValKind::ParticleAttrField),
    });

    addOp(g, "Movement Rigid Attach to CP", "C_OP_MovementRigidAttachToCP", Slot::Operator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("control point number", "m_nControlPointNumber"),
        fm("scale control point number", "m_nScaleControlPoint"),
        fm("scale control point field", "m_nScaleCPField"),
        fm("cache attribute to read from", "m_nFieldInput", ValKind::ParticleAttrField),
        fm("attribute to write to", "m_nFieldOutput", ValKind::ParticleAttrField),
        fm("local space", "m_bOffsetLocal"),
    });

    // =========================================================================
    // FORCE GENERATORS (6)
    // =========================================================================
    addOp(g, "random force", "C_OP_RandomForce", Slot::ForceGenerator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("min force", "m_MinForce"),
        fm("max force", "m_MaxForce"),
    });

    addOp(g, "twist around axis", "C_OP_TwistAroundAxis", Slot::ForceGenerator, WriteKind::None, 0, nullptr, 19, Special::TwistAroundAxis, {
        fm("amount of force", "m_fForceAmount"),
        fm("twist axis", "m_TwistAxis"),
        fm("object local space axis 0/1", "m_bLocalSpace"),
        fm("control point", "m_nControlPointNumber"),
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
    });

    addOp(g, "Pull towards control point", "C_OP_AttractToControlPoint", Slot::ForceGenerator, WriteKind::None, 0, nullptr, 19, Special::AttractToCP, {
        fm("amount of force", "m_fForceAmount", ValKind::FloatInput),
        fm("falloff power", "m_fFalloffPower"),
        fm("component scale", "m_vecComponentScale"),
        fm("event horizon threshold distance for max force", "m_fMinimumDistance"),
    });

    addOp(g, "time varying force", "C_OP_TimeVaryingForce", Slot::ForceGenerator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("time to start transition", "m_flStartLerpTime"),
        fm("starting force", "m_StartingForce"),
        fm("time to end transition", "m_flEndLerpTime"),
        fm("ending force", "m_EndingForce"),
    });

    addOp(g, "turbulent force", "C_OP_TurbulenceForce", Slot::ForceGenerator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("noise scale 0", "m_flNoiseCoordScale0"),
        fm("noise scale 1", "m_flNoiseCoordScale1"),
        fm("noise scale 2", "m_flNoiseCoordScale2"),
        fm("noise scale 3", "m_flNoiseCoordScale3"),
        fm("noise amount 0", "m_vecNoiseAmount0"),
        fm("noise amount 1", "m_vecNoiseAmount1"),
        fm("noise amount 2", "m_vecNoiseAmount2"),
        fm("noise amount 3", "m_vecNoiseAmount3"),
    });

    addOp(g, "Force based on distance from plane", "C_OP_ForceBasedOnDistanceToPlane", Slot::ForceGenerator, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("min distance from plane", "m_flMinDist"),
        fm("force at min distance", "m_vecForceAtMinDist"),
        fm("max distance from plane", "m_flMaxDist"),
        fm("force at max distance", "m_vecForceAtMaxDist"),
        fm("plane normal", "m_vecPlaneNormal"),
        fm("control point number", "m_nControlPointNumber"),
        fm("exponent", "m_flExponent"),
    });

    // =========================================================================
    // CONSTRAINTS (4 CS:GO + 1 L4D2)
    // =========================================================================
    addOp(g, "Collision via traces", "C_OP_WorldTraceConstraint", Slot::Constraint, WriteKind::None, 0, nullptr, 19, Special::WorldTraceConstraint, {
        fm("control point for fast collision tests", "m_nCP"),
        fm("control point offset for fast collisions", "m_vecCpOffset"),
        fm("collision mode", "m_nCollisionMode", ValKind::CollisionMode),
        fm("minimum detail collision mode", "m_nCollisionModeMin", ValKind::CollisionMode),
        fm("trace set", "m_nTraceSet", ValKind::TraceSet),
        fm("collision group", "m_CollisionGroupName"),
        fm("world only", "m_bWorldOnly"),
        fm("brush only", "m_bBrushOnly"),
        fm("include water", "m_bIncludeWater"),
        fm("cp entity to ignore for collisions", "m_nIgnoreCP"),
        fm("control point movement distance tolerance", "m_flCpMovementTolerance"),
        fm("plane cache retest rate", "m_flRetestRate"),
        fm("trace accuracy tolerance", "m_flTraceTolerance"),
        fm("amount of bounce", "m_flBounceAmount", ValKind::FloatInput),
        fm("amount of slide", "m_flSlideAmount", ValKind::FloatInput),
        fm("radius scale", "m_flRadiusScale", ValKind::FloatInput),
        fm("kill particle on collision", "m_bKillonContact"),
        fm("minimum speed to kill on collision", "m_flMinSpeed"),
        fm("set normal", "m_bSetNormal"),
    });

    addOp(g, "Constrain distance to control point", "C_OP_ConstrainDistance", Slot::Constraint, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("minimum distance", "m_fMinDistance", ValKind::FloatInput),
        fm("maximum distance", "m_fMaxDistance", ValKind::FloatInput),
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
        fm("offset of center", "m_CenterOffset"),
        fm("global center point", "m_bGlobalCenter"),
    });

    addOp(g, "Prevent passing through a plane", "C_OP_PlanarConstraint", Slot::Constraint, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("plane point", "m_PointOnPlane"),
        fm("plane normal", "m_PlaneNormal"),
        fm("control point number", "m_nControlPointNumber"),
        fm("control_point_number", "m_nControlPointNumber"),
        fm("global origin", "m_bGlobalOrigin"),
        fm("global normal", "m_bGlobalNormal"),
        fm("radius scale", "m_flRadiusScale", ValKind::FloatInput),
        fm("falloff distance from control point", "m_flMaximumDistanceToCP", ValKind::FloatInput),
    });

    addOp(g, "Constrain distance to path between two control points", "C_OP_ConstrainDistanceToPath", Slot::Constraint, WriteKind::None, 0, nullptr, 19, Special::ConstrainDistanceToPath, {
        fm("minimum distance", "m_fMinDistance"),
        fm("maximum distance", "m_flMaxDistance0"),
        fm("maximum distance middle", "m_flMaxDistanceMid"),
        fm("maximum distance end", "m_flMaxDistance1"),
        fm("travel time", "m_flTravelTime"),
        fm("travel time scale field", "m_nFieldScale", ValKind::ParticleAttrField),
        fm("manual time placement field", "m_nManualTField", ValKind::ParticleAttrField),
    });

    addOp(g, "Constrain particles to a box", "C_OP_BoxConstraint", Slot::Constraint, WriteKind::None, 0, nullptr, 19, Special::Standard, {
        fm("min coords", "m_vecMin", ValKind::VecInput),
        fm("max coords", "m_vecMax", ValKind::VecInput),
        fm("min", "m_vecMin", ValKind::VecInput),
        fm("max", "m_vecMax", ValKind::VecInput),
        fm("control point", "m_nCP"),
        fm("control point number", "m_nCP"),
        fm("use local space", "m_bLocalSpace"),
        fm("take radius into account", "m_bAccountForRadius"),
    });

    return data;
}

const CatalogData& catalog()
{
    static const CatalogData kData = buildCatalog();
    return kData;
}

} // namespace

QString ParticleOperatorCatalog::resolveCanonicalName(QStringView rawFunctionName)
{
    const QString trimmed = rawFunctionName.trimmed().toString();
    const QString lower = trimmed.toLower();
    const auto& aliases = legacyAliasTable();
    if (const auto it = aliases.constFind(lower); it != aliases.constEnd()) {
        return it.value();
    }
    return trimmed;
}

bool ParticleOperatorCatalog::isPreEmissionClass(QStringView cs2ClassName)
{
    return preEmissionClasses().contains(cs2ClassName.toString());
}

const OperatorDescriptor* ParticleOperatorCatalog::findOperator(QStringView rawOrCanonicalName,
                                                                ParticleSourceSlot sourceSlot)
{
    const QString canonicalLower = resolveCanonicalName(rawOrCanonicalName).toLower();
    const auto& data = catalog();

    if (sourceSlot == ParticleSourceSlot::Initializer) {
        if (const auto it = data.initializerOverrides.constFind(canonicalLower);
            it != data.initializerOverrides.constEnd()) {
            return &it.value();
        }
    } else if (sourceSlot == ParticleSourceSlot::Operator) {
        if (const auto it = data.operatorOverrides.constFind(canonicalLower);
            it != data.operatorOverrides.constEnd()) {
            return &it.value();
        }
    }

    if (const auto it = data.generalMap.constFind(canonicalLower); it != data.generalMap.constEnd()) {
        return &it.value();
    }
    if (const auto it = data.operatorOverrides.constFind(canonicalLower); it != data.operatorOverrides.constEnd()) {
        return &it.value();
    }
    if (const auto it = data.initializerOverrides.constFind(canonicalLower); it != data.initializerOverrides.constEnd()) {
        return &it.value();
    }
    return nullptr;
}

const FieldMapping* ParticleOperatorCatalog::findCommonFunctionField(QStringView s1AttrNameLower)
{
    const auto& table = commonFunctionFieldTable();
    if (const auto it = table.constFind(s1AttrNameLower.toString()); it != table.constEnd()) {
        return &it.value();
    }
    return nullptr;
}

QString ParticleOperatorCatalog::endCapModeToString(int value)
{
    switch (value) {
    case 0:
        return QStringLiteral("PARTICLE_ENDCAP_ENDCAP_OFF");
    case 1:
        return QStringLiteral("PARTICLE_ENDCAP_ENDCAP_ON");
    case -1:
    default:
        return QStringLiteral("PARTICLE_ENDCAP_ALWAYS_ON");
    }
}

QString ParticleOperatorCatalog::setMethodToString(int value)
{
    switch (value) {
    case 1:
        return QStringLiteral("PARTICLE_SET_SCALE_INITIAL_VALUE");
    case 2:
        return QStringLiteral("PARTICLE_SET_ADD_TO_INITIAL_VALUE");
    case 3:
        return QStringLiteral("PARTICLE_SET_RAMP_CURRENT_VALUE");
    case 4:
        return QStringLiteral("PARTICLE_SET_SCALE_CURRENT_VALUE");
    case 5:
        return QStringLiteral("PARTICLE_SET_ADD_TO_CURRENT_VALUE");
    case 0:
    default:
        return QStringLiteral("PARTICLE_SET_REPLACE_VALUE");
    }
}

QString ParticleOperatorCatalog::collisionModeToString(int value)
{
    switch (value) {
    case -1:
        return QStringLiteral("COLLISION_MODE_DISABLED");
    case 0:
        return QStringLiteral("COLLISION_MODE_INITIAL_TRACE_DOWN");
    case 1:
        return QStringLiteral("COLLISION_MODE_PER_FRAME_PLANESET");
    case 2:
        return QStringLiteral("COLLISION_MODE_USE_NEAREST_TRACE");
    case 3:
    default:
        return QStringLiteral("COLLISION_MODE_PER_PARTICLE_TRACE");
    }
}

QString ParticleOperatorCatalog::traceSetToString(int value)
{
    switch (value) {
    case 1:
        return QStringLiteral("PARTICLE_TRACE_SET_STATIC");
    case 2:
        return QStringLiteral("PARTICLE_TRACE_SET_STATIC_AND_KEYFRAMED");
    case 3:
        return QStringLiteral("PARTICLE_TRACE_SET_DYNAMIC");
    case 0:
    default:
        return QStringLiteral("PARTICLE_TRACE_SET_ALL");
    }
}

QString ParticleOperatorCatalog::orientationTypeToString(int value)
{
    switch (value) {
    case 1:
        return QStringLiteral("PARTICLE_ORIENTATION_SCREEN_Z_ALIGNED");
    case 2:
        return QStringLiteral("PARTICLE_ORIENTATION_WORLD_Z_ALIGNED");
    case 3:
        return QStringLiteral("PARTICLE_ORIENTATION_ALIGN_TO_PARTICLE_NORMAL");
    case 4:
        return QStringLiteral("PARTICLE_ORIENTATION_SCREENALIGN_TO_PARTICLE_NORMAL");
    case 5:
        return QStringLiteral("PARTICLE_ORIENTATION_FULL_3AXIS_ROTATION");
    case 0:
    default:
        return QStringLiteral("PARTICLE_ORIENTATION_SCREEN_ALIGNED");
    }
}

QString ParticleOperatorCatalog::colorBlendModeToString(int value)
{
    switch (value) {
    case 1:
        return QStringLiteral("PARTICLEBLEND_OVERLAY");
    case 2:
        return QStringLiteral("PARTICLEBLEND_DARKEN");
    case 3:
        return QStringLiteral("PARTICLEBLEND_LIGHTEN");
    case 4:
        return QStringLiteral("PARTICLEBLEND_MULTIPLY");
    case 0:
    default:
        return QStringLiteral("PARTICLEBLEND_DEFAULT");
    }
}

} // namespace Domain::Particle
