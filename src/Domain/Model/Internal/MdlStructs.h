#pragma once

#include <cstdint>

namespace Domain::Model::Internal {

#pragma pack(push, 1)

// ============================================================================
// MDL (IDST v44-v49) Structures
// ============================================================================

constexpr uint32_t kMdlMagic = 0x54534449u; // 'IDST'
constexpr int32_t kMdlMinVersion = 44;
constexpr int32_t kMdlMaxVersion = 49;

constexpr int32_t kStudioHdrFlagsStaticProp = 0x00000010;
constexpr int32_t kStudioHdrFlagsVertAnimFixedPointScale = 0x00200000;
constexpr int32_t kStudioHdrFlagsExtraVertexData = 0x04000000;

constexpr int32_t kStudioProcJiggle = 5;

constexpr int32_t kStudioAnimLooping = 0x0001;
constexpr int32_t kStudioAnimDelta = 0x0004;
constexpr int32_t kStudioAnimAllZeros = 0x0020;

constexpr uint8_t kStudioRleRawPos = 0x01;
constexpr uint8_t kStudioRleRawRot = 0x02;
constexpr uint8_t kStudioRleAnimPos = 0x04;
constexpr uint8_t kStudioRleAnimRot = 0x08;
constexpr uint8_t kStudioRleDelta = 0x10;
constexpr uint8_t kStudioRleRawRot2 = 0x20;

constexpr int32_t kNewEventStyle = (1 << 10);

struct StudioHdr {
    uint32_t id;
    int32_t version;
    int32_t checksum;
    char name[64];
    int32_t length;
    float eyePosition[3];
    float illumPosition[3];
    float hullMin[3];
    float hullMax[3];
    float viewBbMin[3];
    float viewBbMax[3];
    int32_t flags;
    int32_t numBones;
    int32_t boneIndex;
    int32_t numBoneControllers;
    int32_t boneControllerIndex;
    int32_t numHitboxSets;
    int32_t hitboxSetIndex;
    int32_t numLocalAnim;
    int32_t localAnimIndex;
    int32_t numLocalSeq;
    int32_t localSeqIndex;
    int32_t activityListVersion;
    int32_t eventsIndexed;
    int32_t numTextures;
    int32_t textureIndex;
    int32_t numCdTextures;
    int32_t cdTextureIndex;
    int32_t numSkinRef;
    int32_t numSkinFamilies;
    int32_t skinIndex;
    int32_t numBodyParts;
    int32_t bodyPartIndex;
    int32_t numLocalAttachments;
    int32_t localAttachmentIndex;
    int32_t numLocalNodes;
    int32_t localNodeIndex;
    int32_t localNodeNameIndex;
    int32_t numFlexDesc;
    int32_t flexDescIndex;
    int32_t numFlexControllers;
    int32_t flexControllerIndex;
    int32_t numFlexRules;
    int32_t flexRuleIndex;
    int32_t numIkChains;
    int32_t ikChainIndex;
    int32_t numMouths;
    int32_t mouthIndex;
    int32_t numLocalPoseParameters;
    int32_t localPoseParamIndex;
    int32_t surfacePropIndex;
    int32_t keyValueIndex;
    int32_t keyValueSize;
    int32_t numLocalIkAutoplayLocks;
    int32_t localIkAutoplayLockIndex;
    float mass;
    int32_t contents;
    int32_t numIncludeModels;
    int32_t includeModelIndex;
    int32_t virtualModel;
    int32_t szAnimBlockNameIndex;
    int32_t numAnimBlocks;
    int32_t animBlockIndex;
    int32_t animBlockModel;
    int32_t boneTableByNameIndex;
    int32_t pVertexBase;
    int32_t pIndexBase;
    uint8_t constDirectionalLightDot;
    uint8_t rootLod;
    uint8_t numAllowedRootLods;
    uint8_t unused1;
    int32_t unused4;
    int32_t numFlexControllerUi;
    int32_t flexControllerUiIndex;
    float vertAnimFixedPointScale;
    int32_t surfacePropLookup;
    int32_t studioHdr2Index;
    int32_t unused2;
};
static_assert(sizeof(StudioHdr) == 408, "StudioHdr must be 408 bytes");

struct StudioHdr2 {
    int32_t numSrcBoneTransform;
    int32_t srcBoneTransformIndex;
    int32_t illumPositionAttachmentIndex;
    float maxEyeDeflection;
    int32_t linearBoneIndex;
    int32_t szNameIndex;
    int32_t boneFlexDriverCount;
    int32_t boneFlexDriverIndex;
};
static_assert(sizeof(StudioHdr2) == 32, "StudioHdr2 prefix must be 32 bytes");

struct StudioBone {
    int32_t szNameIndex;
    int32_t parent;
    int32_t boneController[6];
    float pos[3];
    float quat[4];
    float rot[3];
    float posScale[3];
    float rotScale[3];
    float poseToBone[12];
    float qAlignment[4];
    int32_t flags;
    int32_t procType;
    int32_t procIndex;
    int32_t physicsBone;
    int32_t surfacePropIdx;
    int32_t contents;
    int32_t surfacePropLookup;
    int32_t unused[7];
};
static_assert(sizeof(StudioBone) == 216, "StudioBone must be 216 bytes");

struct StudioJiggleBone {
    int32_t flags;
    float length;
    float tipMass;
    float yawStiffness;
    float yawDamping;
    float pitchStiffness;
    float pitchDamping;
    float alongStiffness;
    float alongDamping;
    float angleLimit;
    float minYaw;
    float maxYaw;
    float yawFriction;
    float yawBounce;
    float minPitch;
    float maxPitch;
    float pitchFriction;
    float pitchBounce;
    float baseMass;
    float baseStiffness;
    float baseDamping;
    float baseMinLeft;
    float baseMaxLeft;
    float baseLeftFriction;
    float baseMinUp;
    float baseMaxUp;
    float baseUpFriction;
    float baseMinForward;
    float baseMaxForward;
    float baseForwardFriction;
};
static_assert(sizeof(StudioJiggleBone) == 120, "StudioJiggleBone must be 120 bytes");

struct StudioAttachment {
    int32_t szNameIndex;
    uint32_t flags;
    int32_t localBone;
    float local[12];
    int32_t unused[8];
};
static_assert(sizeof(StudioAttachment) == 92, "StudioAttachment must be 92 bytes");

struct StudioHitboxSet {
    int32_t szNameIndex;
    int32_t numHitboxes;
    int32_t hitboxIndex;
};
static_assert(sizeof(StudioHitboxSet) == 12, "StudioHitboxSet must be 12 bytes");

struct StudioBbox {
    int32_t bone;
    int32_t group;
    float bbMin[3];
    float bbMax[3];
    int32_t szHitboxNameIndex;
    int32_t unused[8];
};
static_assert(sizeof(StudioBbox) == 68, "StudioBbox must be 68 bytes");

struct StudioTexture {
    int32_t szNameIndex;
    int32_t flags;
    int32_t used;
    int32_t unused1;
    int32_t material;
    int32_t clientMaterial;
    int32_t unused[10];
};
static_assert(sizeof(StudioTexture) == 64, "StudioTexture must be 64 bytes");

struct StudioBodyPart {
    int32_t szNameIndex;
    int32_t numModels;
    int32_t base;
    int32_t modelIndex;
};
static_assert(sizeof(StudioBodyPart) == 16, "StudioBodyPart must be 16 bytes");

struct StudioModel {
    char name[64];
    int32_t type;
    float boundingRadius;
    int32_t numMeshes;
    int32_t meshIndex;
    int32_t numVertices;
    int32_t vertexIndex;
    int32_t tangentsIndex;
    int32_t numAttachments;
    int32_t attachmentIndex;
    int32_t numEyeballs;
    int32_t eyeballIndex;
    int32_t vertexDataPtr;
    int32_t tangentDataPtr;
    int32_t unused[8];
};
static_assert(sizeof(StudioModel) == 148, "StudioModel must be 148 bytes");

struct StudioMesh {
    int32_t material;
    int32_t modelIndex;
    int32_t numVertices;
    int32_t vertexOffset;
    int32_t numFlexes;
    int32_t flexIndex;
    int32_t materialType;
    int32_t materialParam;
    int32_t meshId;
    float center[3];
    int32_t modelVertexDataPtr;
    int32_t numLodVertexes[8];
    int32_t unused[8];
};
static_assert(sizeof(StudioMesh) == 116, "StudioMesh must be 116 bytes");

struct StudioFlexDesc {
    int32_t szFacsIndex;
};
static_assert(sizeof(StudioFlexDesc) == 4, "StudioFlexDesc must be 4 bytes");

struct StudioFlex {
    int32_t flexDesc;
    float target0;
    float target1;
    float target2;
    float target3;
    int32_t numVerts;
    int32_t vertIndex;
    int32_t flexPair;
    uint8_t vertAnimType;
    uint8_t unusedChar[3];
    int32_t unused[6];
};
static_assert(sizeof(StudioFlex) == 60, "StudioFlex must be 60 bytes");

struct StudioVertAnim {
    uint16_t index;
    uint8_t speed;
    uint8_t side;
    uint16_t delta[3];
    uint16_t nDelta[3];
};
static_assert(sizeof(StudioVertAnim) == 16, "StudioVertAnim must be 16 bytes");

struct StudioVertAnimWrinkle {
    StudioVertAnim base;
    int16_t wrinkleDelta;
};
static_assert(sizeof(StudioVertAnimWrinkle) == 18, "StudioVertAnimWrinkle must be 18 bytes");

struct StudioModelGroup {
    int32_t szLabelIndex;
    int32_t szNameIndex;
};
static_assert(sizeof(StudioModelGroup) == 8, "StudioModelGroup must be 8 bytes");

struct StudioAnimBlock {
    int32_t dataStart;
    int32_t dataEnd;
};
static_assert(sizeof(StudioAnimBlock) == 8, "StudioAnimBlock must be 8 bytes");

struct StudioAnimDesc {
    int32_t basePtr;
    int32_t szNameIndex;
    float fps;
    int32_t flags;
    int32_t numFrames;
    int32_t numMovements;
    int32_t movementIndex;
    int32_t unused1[6];
    int32_t animBlock;
    int32_t animIndex;
    int32_t numIkRules;
    int32_t ikRuleIndex;
    int32_t animBlockIkRuleIndex;
    int32_t numLocalHierarchy;
    int32_t localHierarchyIndex;
    int32_t sectionIndex;
    int32_t sectionFrames;
    int16_t zeroFrameSpan;
    int16_t zeroFrameCount;
    int32_t zeroFrameIndex;
    float zeroFrameStallTime;
};
static_assert(sizeof(StudioAnimDesc) == 100, "StudioAnimDesc must be 100 bytes");

struct StudioAnimSection {
    int32_t animBlock;
    int32_t animIndex;
};
static_assert(sizeof(StudioAnimSection) == 8, "StudioAnimSection must be 8 bytes");

struct StudioSeqDesc {
    int32_t basePtr;
    int32_t szLabelIndex;
    int32_t szActivityNameIndex;
    int32_t flags;
    int32_t activity;
    int32_t actWeight;
    int32_t numEvents;
    int32_t eventIndex;
    float bbMin[3];
    float bbMax[3];
    int32_t numBlends;
    int32_t animIndexIndex;
    int32_t movementIndex;
    int32_t groupSize[2];
    int32_t paramIndex[2];
    float paramStart[2];
    float paramEnd[2];
    int32_t paramParent;
    float fadeInTime;
    float fadeOutTime;
    int32_t localEntryNode;
    int32_t localExitNode;
    int32_t nodeFlags;
    float entryPhase;
    float exitPhase;
    float lastFrame;
    int32_t nextSeq;
    int32_t pose;
    int32_t numIkRules;
    int32_t numAutoLayers;
    int32_t autoLayerIndex;
    int32_t weightListIndex;
    int32_t poseKeyIndex;
    int32_t numIkLocks;
    int32_t ikLockIndex;
    int32_t keyValueIndex;
    int32_t keyValueSize;
    int32_t cyclePoseIndex;
    int32_t activityModifierIndex;
    int32_t numActivityModifiers;
    int32_t unused[5];
};
static_assert(sizeof(StudioSeqDesc) == 212, "StudioSeqDesc must be 212 bytes");

struct StudioEvent {
    float cycle;
    int32_t event;
    int32_t type;
    char options[64];
    int32_t szEventIndex;
};
static_assert(sizeof(StudioEvent) == 80, "StudioEvent must be 80 bytes");

// ============================================================================
// VVD (IDSV v4) Structures
// ============================================================================

constexpr uint32_t kVvdMagic = 0x56534449u; // 'IDSV'
constexpr int32_t kVvdVersion = 4;

struct VvdHeader {
    uint32_t id;
    int32_t version;
    int32_t checksum;
    int32_t numLods;
    int32_t numLodVertexes[8];
    int32_t numFixups;
    int32_t fixupTableStart;
    int32_t vertexDataStart;
    int32_t tangentDataStart;
};
static_assert(sizeof(VvdHeader) == 64, "VvdHeader must be 64 bytes");

struct VvdFixup {
    int32_t lod;
    int32_t sourceVertexId;
    int32_t numVertexes;
};
static_assert(sizeof(VvdFixup) == 12, "VvdFixup must be 12 bytes");

struct VvdVertex {
    float boneWeight[3];
    uint8_t bone[3];
    uint8_t numBones;
    float pos[3];
    float normal[3];
    float texCoord[2];
};
static_assert(sizeof(VvdVertex) == 48, "VvdVertex must be 48 bytes");

struct VvdExtraVertexHeader {
    int32_t count;
    int32_t totalBytes;
};
static_assert(sizeof(VvdExtraVertexHeader) == 8, "VvdExtraVertexHeader must be 8 bytes");

struct VvdExtraVertexAttribute {
    int32_t type;
    int32_t offset;
    int32_t bytesPerVertex;
};
static_assert(sizeof(VvdExtraVertexAttribute) == 12, "VvdExtraVertexAttribute must be 12 bytes");

// ============================================================================
// VTX (.dx90.vtx v7) Structures
// ============================================================================

constexpr int32_t kVtxVersion = 7;

struct VtxFileHeader {
    int32_t version;
    int32_t vertCacheSize;
    uint16_t maxBonesPerStrip;
    uint16_t maxBonesPerTri;
    int32_t maxBonesPerVert;
    int32_t checkSum;
    int32_t numLods;
    int32_t materialReplacementListOffset;
    int32_t numBodyParts;
    int32_t bodyPartOffset;
};
static_assert(sizeof(VtxFileHeader) == 36, "VtxFileHeader must be 36 bytes");

struct VtxBodyPartHeader {
    int32_t numModels;
    int32_t modelOffset;
};
static_assert(sizeof(VtxBodyPartHeader) == 8, "VtxBodyPartHeader must be 8 bytes");

struct VtxModelHeader {
    int32_t numLods;
    int32_t lodOffset;
};
static_assert(sizeof(VtxModelHeader) == 8, "VtxModelHeader must be 8 bytes");

struct VtxModelLodHeader {
    int32_t numMeshes;
    int32_t meshOffset;
    float switchPoint;
};
static_assert(sizeof(VtxModelLodHeader) == 12, "VtxModelLodHeader must be 12 bytes");

struct VtxMeshHeader {
    int32_t numStripGroups;
    int32_t stripGroupHeaderOffset;
    uint8_t flags;
};
static_assert(sizeof(VtxMeshHeader) == 9, "VtxMeshHeader must be 9 bytes");

struct VtxStripGroupHeaderBase {
    int32_t numVerts;
    int32_t vertOffset;
    int32_t numIndices;
    int32_t indexOffset;
    int32_t numStrips;
    int32_t stripOffset;
    uint8_t flags;
};
static_assert(sizeof(VtxStripGroupHeaderBase) == 25, "VtxStripGroupHeaderBase must be 25 bytes");

struct VtxStripHeaderBase {
    int32_t numIndices;
    int32_t indexOffset;
    int32_t numVerts;
    int32_t vertOffset;
    int16_t numBones;
    uint8_t flags;
    int32_t numBoneStateChanges;
    int32_t boneStateChangeOffset;
};
static_assert(sizeof(VtxStripHeaderBase) == 27, "VtxStripHeaderBase must be 27 bytes");

struct VtxVertex {
    uint8_t boneWeightIndex[3];
    uint8_t numBones;
    uint16_t origMeshVertId;
    int8_t boneId[3];
};
static_assert(sizeof(VtxVertex) == 9, "VtxVertex must be 9 bytes");

// ============================================================================
// PHY (VPhysics / IVPS) Structures
// ============================================================================

struct PhyHeader {
    int32_t size;
    int32_t id;
    int32_t solidCount;
    int32_t checkSum;
};
static_assert(sizeof(PhyHeader) == 16, "PhyHeader must be 16 bytes");

struct PhyCompactSurfaceHeader {
    char vphysicsId[4]; // 'VPHY'
    int16_t version;
    int16_t modelType;
    int32_t surfaceSize;
    float dragAxisAreas[3];
    int32_t axisMapSize;
};
static_assert(sizeof(PhyCompactSurfaceHeader) == 28, "PhyCompactSurfaceHeader (without leading size) must be 28 bytes");

struct IvpCompactSurface {
    float massCenter[3];
    float rotationInertia[3];
    float upperLimitRadius;
    uint32_t packedDeviationAndByteSize; // max_factor_surface_deviation:8, byte_size:24
    int32_t offsetLedgeTreeRoot;         // +32 from IvpCompactSurface start
    int32_t dummy[3];                    // dummy[2] == 'IVPS'
};
static_assert(sizeof(IvpCompactSurface) == 48, "IvpCompactSurface must be 48 bytes");

struct IvpCompactLedgeTreeNode {
    int32_t offsetRightNode;
    int32_t offsetCompactLedge;
    float center[3];
    float radius;
    uint8_t boxSizes[3];
    uint8_t free0;
};
static_assert(sizeof(IvpCompactLedgeTreeNode) == 28, "IvpCompactLedgeTreeNode must be 28 bytes");

struct IvpCompactLedge {
    int32_t cPointOffset;
    int32_t clientData; // bone_index in Valve ragdolls (1-based: boneIndex - 1 in MDL)
    uint32_t packedFlags;
    int16_t nTriangles;
    int16_t forFutureUse;
};
static_assert(sizeof(IvpCompactLedge) == 16, "IvpCompactLedge must be 16 bytes");

struct IvpCompactTriangle {
    uint32_t triInfo;
    uint32_t edges[3]; // low 16 bits = start_point_index
};
static_assert(sizeof(IvpCompactTriangle) == 16, "IvpCompactTriangle must be 16 bytes");

#pragma pack(pop)

} // namespace Domain::Model::Internal
