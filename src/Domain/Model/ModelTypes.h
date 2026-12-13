#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include <array>
#include <cstdint>

namespace Domain::Model {

// ============================================================================
// Geometry & BlendShapes (Flexes)
// ============================================================================

struct ModelVertex {
    std::array<float, 3> pos{0.0f, 0.0f, 0.0f};
    std::array<float, 4> boneWeights{0.0f, 0.0f, 0.0f, 0.0f};
    std::array<int, 4> boneIndices{0, 0, 0, 0};
    int numBones = 0;
};

struct ModelFlexDelta {
    int vertexIndex = 0;
    std::array<float, 3> posDelta{0.0f, 0.0f, 0.0f};
    std::array<float, 3> normalDelta{0.0f, 0.0f, 0.0f};
};

struct ModelFlexChannel {
    QString name;
    int flexDescIndex = 0;
    QVector<ModelFlexDelta> deltas;
};

struct ModelMesh {
    int materialIndex = 0;
    QVector<ModelVertex> vertices;
    QVector<int> indices;
    QVector<std::array<float, 3>> cornerNormals;
    QVector<std::array<float, 2>> cornerUv0;
    QVector<std::array<float, 2>> cornerUv1;
    QVector<ModelFlexChannel> flexChannels;
};

struct ModelLod {
    int lodIndex = 0;
    float switchPoint = 0.0f;
    QVector<ModelMesh> meshes;
};

struct ModelSubModel {
    QString name;
    bool isBlank = false;
    QVector<ModelLod> lods;
};

struct ModelBodyPart {
    QString name;
    int base = 1;
    QVector<ModelSubModel> subModels;
};

// ============================================================================
// Skeleton & JiggleBones
// ============================================================================

struct ModelBone {
    QString name;
    int parentIndex = -1;
    std::array<float, 3> pos{0.0f, 0.0f, 0.0f};
    std::array<float, 4> quat{0.0f, 0.0f, 0.0f, 1.0f};
    std::array<float, 3> eulerRad{0.0f, 0.0f, 0.0f};
    std::array<float, 3> posScale{0.0f, 0.0f, 0.0f};
    std::array<float, 3> rotScale{0.0f, 0.0f, 0.0f};
    std::array<float, 12> poseToBone{
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f
    };
    int flags = 0;
    bool doNotDiscard = false;
    bool isOfficialCs2Bone = false;
};

enum class ModelJiggleBoneFlag : int {
    None = 0,
    IsFlexible = 0x01,
    IsRigid = 0x02,
    HasYawConstraint = 0x04,
    HasPitchConstraint = 0x08,
    HasAngleConstraint = 0x10,
    HasLengthConstraint = 0x20,
    HasBaseSpring = 0x40,
    IsBoing = 0x80,
};

struct ModelJiggleBone {
    QString boneName;
    int boneIndex = -1;
    int flags = 0;
    float length = 0.0f;
    float tipMass = 0.0f;
    float yawStiffness = 0.0f;
    float yawDamping = 0.0f;
    float pitchStiffness = 0.0f;
    float pitchDamping = 0.0f;
    float alongStiffness = 0.0f;
    float alongDamping = 0.0f;
    float angleLimit = 0.0f;
    float minYaw = 0.0f;
    float maxYaw = 0.0f;
    float yawFriction = 0.0f;
    float yawBounce = 0.0f;
    float minPitch = 0.0f;
    float maxPitch = 0.0f;
    float pitchFriction = 0.0f;
    float pitchBounce = 0.0f;
    float baseMass = 0.0f;
    float baseStiffness = 0.0f;
    float baseDamping = 0.0f;
    float baseMinLeft = 0.0f;
    float baseMaxLeft = 0.0f;
    float baseLeftFriction = 0.0f;
    float baseMinUp = 0.0f;
    float baseMaxUp = 0.0f;
    float baseUpFriction = 0.0f;
    float baseMinForward = 0.0f;
    float baseMaxForward = 0.0f;
    float baseForwardFriction = 0.0f;
};

// ============================================================================
// Bone Constraints, AnimGraph2 & NmSkeleton (CharacterRig)
// ============================================================================

enum class ModelBoneConstraintKind : int {
    Parent = 0,
    Orient = 1,
    Point = 2,
    Aim = 3,
    TiltTwist = 4,
};

struct ModelBoneConstraint {
    ModelBoneConstraintKind kind = ModelBoneConstraintKind::Parent;
    QString name;
    QString constrainedBone;
    QString parentBone;
    QString secondaryParentBone;
    float weight = 1.0f;
    float secondaryWeight = 0.0f;
    std::array<float, 3> translationOffset{0.0f, 0.0f, 0.0f};
    std::array<float, 3> rotationOffsetXyzDeg{0.0f, 0.0f, 0.0f};
    std::array<float, 3> slaveRelativeOrigin{0.0f, 0.0f, 0.0f};
    std::array<float, 3> slaveRelativeAngles{0.0f, 0.0f, 0.0f};
    int tiltAxis = 0;
    int twistAxis = 0;
    std::array<float, 3> aimUpVector{0.0f, 0.0f, 1.0f};
    std::array<float, 3> aimForwardVector{1.0f, 0.0f, 0.0f};
};

struct ModelAnimGraph2Binding {
    QString identifier;
    QString graphPath;
};

struct ModelNmSkeletonBinding {
    QString skeletonPath;
    bool doNotDiscardSkeletonBones = false;
};

// ============================================================================
// Attachments & Hitboxes
// ============================================================================

struct ModelAttachment {
    QString name;
    int parentBoneIndex = -1;
    QString parentBoneName;
    std::array<float, 3> relativeOrigin{0.0f, 0.0f, 0.0f};
    std::array<float, 3> relativeAnglesDeg{0.0f, 0.0f, 0.0f};
    bool ignoreRotation = false;
};

struct ModelHitbox {
    QString name;
    int boneIndex = -1;
    QString boneName;
    int group = 0;
    std::array<float, 3> mins{0.0f, 0.0f, 0.0f};
    std::array<float, 3> maxs{0.0f, 0.0f, 0.0f};
};

struct ModelHitboxSet {
    QString name;
    QVector<ModelHitbox> hitboxes;
};

// ============================================================================
// Animations & Sequences
// ============================================================================

struct ModelAnimEvent {
    float cycle = 0.0f;
    int frame = 0;
    QString eventName;
    QString options;
};

struct ModelAnimTrack {
    int boneIndex = -1;
    QString boneName;
    QVector<std::array<float, 3>> positions;
    QVector<std::array<float, 3>> eulerXyzDeg;
};

struct ModelSequence {
    QString name;
    QString activityName;
    int activityWeight = 0;
    float fps = 30.0f;
    int numFrames = 0;
    int flags = 0;
    bool isLooping = false;
    bool isDelta = false;
    bool fromIncludeModel = false;
    QVector<ModelAnimTrack> tracks;
    QVector<ModelAnimEvent> events;
};

// ============================================================================
// Physics (.phy)
// ============================================================================

struct ModelPhysicsHull {
    int solidIndex = 0;
    int ledgeIndex = 0;
    int boneIndex = -1;
    QVector<std::array<float, 3>> vertices;
    QVector<int> indices;
};

struct ModelPhysicsSolid {
    int solidIndex = 0;
    QString name;
    int parentBoneIndex = -1;
    QString parentBoneName;
    QString surfaceProp;
    float mass = 0.0f;
    float volume = 0.0f;
    float damping = 0.0f;
    float rotDamping = 0.0f;
    float inertia = 1.0f;
    float drag = 0.0f;
    QVector<ModelPhysicsHull> hulls;
};

struct ModelRagdollConstraint {
    int parentSolidIndex = -1;
    int childSolidIndex = -1;
    QString parentBoneName;
    QString childBoneName;
    float xMin = 0.0f;
    float xMax = 0.0f;
    float xFriction = 0.0f;
    float yMin = 0.0f;
    float yMax = 0.0f;
    float yFriction = 0.0f;
    float zMin = 0.0f;
    float zMax = 0.0f;
    float zFriction = 0.0f;
};

struct ModelPhysicsData {
    QVector<ModelPhysicsSolid> solids;
    QVector<ModelRagdollConstraint> ragdollConstraints;
    QString rootName;
    float totalMass = 0.0f;
    bool isConcave = false;
    QString rawKeyValuesText;

    bool isEmpty() const noexcept { return solids.isEmpty(); }
};

// ============================================================================
// Top-Level Model Asset IR
// ============================================================================

struct ModelAsset {
    QString canonicalModelPath;
    int mdlVersion = 0;
    int flags = 0;
    bool hasUv2 = false;
    bool isStaticProp = false;
    QString surfaceProp;
    QString primaryRootBoneName;

    std::array<float, 3> hullMin{0.0f, 0.0f, 0.0f};
    std::array<float, 3> hullMax{0.0f, 0.0f, 0.0f};
    std::array<float, 3> viewBbMin{0.0f, 0.0f, 0.0f};
    std::array<float, 3> viewBbMax{0.0f, 0.0f, 0.0f};

    QStringList cdMaterials;
    QStringList textures;
    QVector<QVector<int>> skinFamilies;
    QStringList includeModelPaths;
    QString keyValuesText;

    QVector<ModelBodyPart> bodyParts;
    QVector<ModelBone> bones;
    QVector<ModelJiggleBone> jiggleBones;
    QVector<ModelBoneConstraint> boneConstraints;
    QVector<ModelAnimGraph2Binding> animGraph2Bindings;
    QVector<ModelNmSkeletonBinding> nmSkeletonBindings;
    QVector<ModelAttachment> attachments;
    QVector<ModelHitboxSet> hitboxSets;
    QVector<ModelSequence> sequences;
    ModelPhysicsData physics;

    QStringList warnings;
};

} // namespace Domain::Model
