#include "Domain/Model/CharacterRigRetargeter.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

#include <QCoreApplication>
#include <QHash>
#include <QSet>

#include "Core/Error/ErrorCode.h"

namespace Domain::Model {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kRadToDeg = 180.0 / kPi;

// ============================================================================
// 3D Transform Math (Double Precision)
// ============================================================================

struct Vec3d {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct Quatd {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double w = 1.0;
};

struct Transformd {
    Vec3d pos;
    Quatd quat;
};

Vec3d vecAdd(const Vec3d& a, const Vec3d& b) noexcept
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3d vecSub(const Vec3d& a, const Vec3d& b) noexcept
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Quatd quatNormalize(const Quatd& q) noexcept
{
    const double len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len < 1e-12) {
        return {0.0, 0.0, 0.0, 1.0};
    }
    const double inv = 1.0 / len;
    return {q.x * inv, q.y * inv, q.z * inv, q.w * inv};
}

Quatd quatConj(const Quatd& q) noexcept
{
    return {-q.x, -q.y, -q.z, q.w};
}

Quatd quatMul(const Quatd& a, const Quatd& b) noexcept
{
    return {
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

Vec3d quatRotateVec(const Quatd& q, const Vec3d& v) noexcept
{
    const Quatd qv{v.x, v.y, v.z, 0.0};
    const Quatd r = quatMul(quatMul(q, qv), quatConj(q));
    return {r.x, r.y, r.z};
}

Transformd transformCompose(const Transformd& parent, const Transformd& local) noexcept
{
    return {
        vecAdd(parent.pos, quatRotateVec(parent.quat, local.pos)),
        quatNormalize(quatMul(parent.quat, local.quat)),
    };
}

Transformd transformRelative(const Transformd& parentWorld, const Transformd& childWorld) noexcept
{
    const Quatd invQ = quatConj(quatNormalize(parentWorld.quat));
    Quatd relQ = quatNormalize(quatMul(invQ, childWorld.quat));
    if (relQ.w < 0.0) {
        relQ = {-relQ.x, -relQ.y, -relQ.z, -relQ.w};
    }
    const Vec3d relP = quatRotateVec(invQ, vecSub(childWorld.pos, parentWorld.pos));
    return {relP, relQ};
}

void quatToRotMatrix3x3(const Quatd& qIn, double m[3][3]) noexcept
{
    const Quatd q = quatNormalize(qIn);
    const double xx = q.x * q.x;
    const double yy = q.y * q.y;
    const double zz = q.z * q.z;
    const double xy = q.x * q.y;
    const double xz = q.x * q.z;
    const double yz = q.y * q.z;
    const double wx = q.w * q.x;
    const double wy = q.w * q.y;
    const double wz = q.w * q.z;

    m[0][0] = 1.0 - 2.0 * (yy + zz);
    m[0][1] = 2.0 * (xy - wz);
    m[0][2] = 2.0 * (xz + wy);

    m[1][0] = 2.0 * (xy + wz);
    m[1][1] = 1.0 - 2.0 * (xx + zz);
    m[1][2] = 2.0 * (yz - wx);

    m[2][0] = 2.0 * (xz - wy);
    m[2][1] = 2.0 * (yz + wx);
    m[2][2] = 1.0 - 2.0 * (xx + yy);
}

std::array<float, 3> quatToEulerXyzRad(const Quatd& q) noexcept
{
    double r[3][3];
    quatToRotMatrix3x3(q, r);

    const double sy = -r[2][0];
    double rx = 0.0;
    double ry = 0.0;
    double rz = 0.0;

    if (sy >= 1.0 - 1e-6) {
        ry = kPi * 0.5;
        rx = std::atan2(r[0][1], r[1][1]);
        rz = 0.0;
    } else if (sy <= -1.0 + 1e-6) {
        ry = -kPi * 0.5;
        rx = std::atan2(-r[0][1], r[1][1]);
        rz = 0.0;
    } else {
        ry = std::asin(sy);
        rx = std::atan2(r[2][1], r[2][2]);
        rz = std::atan2(r[1][0], r[0][0]);
    }

    return {static_cast<float>(rx), static_cast<float>(ry), static_cast<float>(rz)};
}

std::array<float, 3> quatToEulerXyzDeg(const Quatd& q) noexcept
{
    const auto rad = quatToEulerXyzRad(q);
    return {
        static_cast<float>(static_cast<double>(rad[0]) * kRadToDeg),
        static_cast<float>(static_cast<double>(rad[1]) * kRadToDeg),
        static_cast<float>(static_cast<double>(rad[2]) * kRadToDeg),
    };
}

std::vector<Transformd> computeWorldTransforms(const QVector<ModelBone>& bones)
{
    const int n = bones.size();
    std::vector<Transformd> world(static_cast<size_t>(n));
    std::vector<uint8_t> computed(static_cast<size_t>(n), 0);

    auto resolve = [&](auto& self, int idx, int depth) -> Transformd {
        if (idx < 0 || idx >= n) {
            return {};
        }
        if (computed[static_cast<size_t>(idx)]) {
            return world[static_cast<size_t>(idx)];
        }
        const ModelBone& b = bones[idx];
        const Transformd local{
            {b.pos[0], b.pos[1], b.pos[2]},
            quatNormalize({b.quat[0], b.quat[1], b.quat[2], b.quat[3]}),
        };
        if (b.parentIndex >= 0 && b.parentIndex < n && b.parentIndex != idx && depth < n) {
            const Transformd parentW = self(self, b.parentIndex, depth + 1);
            world[static_cast<size_t>(idx)] = transformCompose(parentW, local);
        } else {
            world[static_cast<size_t>(idx)] = local;
        }
        computed[static_cast<size_t>(idx)] = 1;
        return world[static_cast<size_t>(idx)];
    };

    for (int i = 0; i < n; ++i) {
        resolve(resolve, i, 0);
    }
    return world;
}

void recomputeDerivedBoneFields(QVector<ModelBone>& bones)
{
    const std::vector<Transformd> world = computeWorldTransforms(bones);
    for (int i = 0; i < bones.size(); ++i) {
        ModelBone& b = bones[i];
        const Quatd localQ = quatNormalize({b.quat[0], b.quat[1], b.quat[2], b.quat[3]});
        b.quat = {
            static_cast<float>(localQ.x),
            static_cast<float>(localQ.y),
            static_cast<float>(localQ.z),
            static_cast<float>(localQ.w),
        };
        b.eulerRad = quatToEulerXyzRad(localQ);

        double rot[3][3];
        quatToRotMatrix3x3(world[static_cast<size_t>(i)].quat, rot);
        const Vec3d& wp = world[static_cast<size_t>(i)].pos;
        for (int row = 0; row < 3; ++row) {
            const double r0 = rot[0][row];
            const double r1 = rot[1][row];
            const double r2 = rot[2][row];
            b.poseToBone[static_cast<size_t>(row * 4 + 0)] = static_cast<float>(r0);
            b.poseToBone[static_cast<size_t>(row * 4 + 1)] = static_cast<float>(r1);
            b.poseToBone[static_cast<size_t>(row * 4 + 2)] = static_cast<float>(r2);
            b.poseToBone[static_cast<size_t>(row * 4 + 3)] =
                static_cast<float>(-(r0 * wp.x + r1 * wp.y + r2 * wp.z));
        }
    }
}

void rotateVecZ90(std::array<float, 3>& v) noexcept
{
    const float x = v[0];
    const float y = v[1];
    v[0] = -y;
    v[1] = x;
}

void rotateAabbZ90(std::array<float, 3>& bMin, std::array<float, 3>& bMax) noexcept
{
    const float xs[2] = {bMin[0], bMax[0]};
    const float ys[2] = {bMin[1], bMax[1]};
    const float zs[2] = {bMin[2], bMax[2]};
    std::array<float, 3> nMin{
        std::numeric_limits<float>::max(),
        std::numeric_limits<float>::max(),
        std::numeric_limits<float>::max()};
    std::array<float, 3> nMax{
        std::numeric_limits<float>::lowest(),
        std::numeric_limits<float>::lowest(),
        std::numeric_limits<float>::lowest()};

    for (float x : xs) {
        for (float y : ys) {
            for (float z : zs) {
                std::array<float, 3> p{x, y, z};
                rotateVecZ90(p);
                for (int c = 0; c < 3; ++c) {
                    nMin[c] = std::min(nMin[c], p[c]);
                    nMax[c] = std::max(nMax[c], p[c]);
                }
            }
        }
    }
    bMin = nMin;
    bMax = nMax;
}

void alignValveBipedToCs2ForwardX(ModelAsset& asset)
{
    // Rotate +90 deg around Z: (-Y forward -> +X forward), keeping +Z up
    for (ModelBodyPart& bp : asset.bodyParts) {
        for (ModelSubModel& sm : bp.subModels) {
            for (ModelLod& lod : sm.lods) {
                for (ModelMesh& mesh : lod.meshes) {
                    for (ModelVertex& v : mesh.vertices) {
                        rotateVecZ90(v.pos);
                    }
                    for (std::array<float, 3>& n : mesh.cornerNormals) {
                        rotateVecZ90(n);
                    }
                    for (ModelFlexChannel& fc : mesh.flexChannels) {
                        for (ModelFlexDelta& d : fc.deltas) {
                            rotateVecZ90(d.posDelta);
                            rotateVecZ90(d.normalDelta);
                        }
                    }
                }
            }
        }
    }

    rotateAabbZ90(asset.hullMin, asset.hullMax);
    rotateAabbZ90(asset.viewBbMin, asset.viewBbMax);

    for (ModelPhysicsSolid& solid : asset.physics.solids) {
        for (ModelPhysicsHull& hull : solid.hulls) {
            for (std::array<float, 3>& v : hull.vertices) {
                rotateVecZ90(v);
            }
        }
    }

    const double s45 = std::sin(kPi * 0.25);
    const double c45 = std::cos(kPi * 0.25);
    const Quatd qZ90{0.0, 0.0, s45, c45};

    for (ModelBone& b : asset.bones) {
        if (b.parentIndex < 0) {
            rotateVecZ90(b.pos);
            const Quatd q = quatNormalize(quatMul(qZ90, {b.quat[0], b.quat[1], b.quat[2], b.quat[3]}));
            b.quat = {
                static_cast<float>(q.x),
                static_cast<float>(q.y),
                static_cast<float>(q.z),
                static_cast<float>(q.w),
            };
        }
    }

    recomputeDerivedBoneFields(asset.bones);
}

void rotateVecYupToZup(std::array<float, 3>& v) noexcept
{
    // Quaternion (0.5, 0.5, 0.5, 0.5): Maya Y-up (x, y, z) -> CS2 Z-up (z, x, y)
    const float x = v[0];
    const float y = v[1];
    const float z = v[2];
    v[0] = z;
    v[1] = x;
    v[2] = y;
}

void rotateAabbYupToZup(std::array<float, 3>& bMin, std::array<float, 3>& bMax) noexcept
{
    rotateVecYupToZup(bMin);
    rotateVecYupToZup(bMax);
    for (int c = 0; c < 3; ++c) {
        if (bMin[c] > bMax[c]) {
            std::swap(bMin[c], bMax[c]);
        }
    }
}

void alignCsgoYupToCs2Zup(ModelAsset& asset)
{
    for (ModelBodyPart& bp : asset.bodyParts) {
        for (ModelSubModel& sm : bp.subModels) {
            for (ModelLod& lod : sm.lods) {
                for (ModelMesh& mesh : lod.meshes) {
                    for (ModelVertex& v : mesh.vertices) {
                        rotateVecYupToZup(v.pos);
                    }
                    for (std::array<float, 3>& n : mesh.cornerNormals) {
                        rotateVecYupToZup(n);
                    }
                    for (ModelFlexChannel& fc : mesh.flexChannels) {
                        for (ModelFlexDelta& d : fc.deltas) {
                            rotateVecYupToZup(d.posDelta);
                            rotateVecYupToZup(d.normalDelta);
                        }
                    }
                }
            }
        }
    }

    rotateAabbYupToZup(asset.hullMin, asset.hullMax);
    rotateAabbYupToZup(asset.viewBbMin, asset.viewBbMax);

    for (ModelPhysicsSolid& solid : asset.physics.solids) {
        for (ModelPhysicsHull& hull : solid.hulls) {
            for (std::array<float, 3>& v : hull.vertices) {
                rotateVecYupToZup(v);
            }
        }
    }

    const Quatd qYupToZup{0.5, 0.5, 0.5, 0.5};
    for (ModelBone& b : asset.bones) {
        if (b.parentIndex < 0) {
            rotateVecYupToZup(b.pos);
            const Quatd q = quatNormalize(quatMul(qYupToZup, {b.quat[0], b.quat[1], b.quat[2], b.quat[3]}));
            b.quat = {
                static_cast<float>(q.x),
                static_cast<float>(q.y),
                static_cast<float>(q.z),
                static_cast<float>(q.w),
            };
        }
    }

    recomputeDerivedBoneFields(asset.bones);
}

// ============================================================================
// Authoritative Source 1 -> CS2 Bone Mapping Tables
// ============================================================================

const QHash<QString, QString>& csgoToCs2Map()
{
    static const QHash<QString, QString> kMap = []() {
        QHash<QString, QString> m;
        // All 86 canonical CS2 bones map 1:1 case-insensitively (83 exist in CS:GO)
        for (const QString& name : Cs2CharacterSkeletonLoader::canonicalBoneNames()) {
            m.insert(name.toLower(), name);
        }
        // CS:GO weapon hand aliases
        m.insert(QStringLiteral("weapon_hand_r"), QStringLiteral("wpn"));
        m.insert(QStringLiteral("weapon_hand_l"), QStringLiteral("hand_L"));
        return m;
    }();
    return kMap;
}

const QHash<QString, QString>& valveBipedToCs2Map()
{
    static const QHash<QString, QString> kMap = {
        // Core spine & head
        {QStringLiteral("valvebiped.bip01_pelvis"), QStringLiteral("pelvis")},
        {QStringLiteral("valvebiped.bip01_spine"), QStringLiteral("spine_0")},
        {QStringLiteral("valvebiped.bip01_spine1"), QStringLiteral("spine_1")},
        {QStringLiteral("valvebiped.bip01_spine2"), QStringLiteral("spine_2")},
        {QStringLiteral("valvebiped.bip01_spine3"), QStringLiteral("spine_3")},
        {QStringLiteral("valvebiped.bip01_spine4"), QStringLiteral("spine_3")},
        {QStringLiteral("valvebiped.bip01_neck"), QStringLiteral("neck_0")},
        {QStringLiteral("valvebiped.bip01_neck1"), QStringLiteral("neck_0")},
        {QStringLiteral("valvebiped.bip01_head"), QStringLiteral("head_0")},
        {QStringLiteral("valvebiped.bip01_head1"), QStringLiteral("head_0")},

        // Left arm
        {QStringLiteral("valvebiped.bip01_l_clavicle"), QStringLiteral("clavicle_L")},
        {QStringLiteral("valvebiped.bip01_l_upperarm"), QStringLiteral("arm_upper_L")},
        {QStringLiteral("valvebiped.bip01_l_forearm"), QStringLiteral("arm_lower_L")},
        {QStringLiteral("valvebiped.bip01_l_hand"), QStringLiteral("hand_L")},
        {QStringLiteral("valvebiped.bip01_l_ulna"), QStringLiteral("arm_lower_L_TWIST")},
        {QStringLiteral("valvebiped.bip01_l_wrist"), QStringLiteral("arm_lower_L_TWIST1")},
        {QStringLiteral("valvebiped.bip01_l_bicep"), QStringLiteral("arm_upper_L_TWIST")},
        {QStringLiteral("valvebiped.bip01_l_shoulder"), QStringLiteral("arm_upper_L_TWIST1")},
        {QStringLiteral("valvebiped.bip01_l_trapezius"), QStringLiteral("scapula_L")},

        // Right arm
        {QStringLiteral("valvebiped.bip01_r_clavicle"), QStringLiteral("clavicle_R")},
        {QStringLiteral("valvebiped.bip01_r_upperarm"), QStringLiteral("arm_upper_R")},
        {QStringLiteral("valvebiped.bip01_r_forearm"), QStringLiteral("arm_lower_R")},
        {QStringLiteral("valvebiped.bip01_r_hand"), QStringLiteral("hand_R")},
        {QStringLiteral("valvebiped.bip01_r_ulna"), QStringLiteral("arm_lower_R_TWIST")},
        {QStringLiteral("valvebiped.bip01_r_wrist"), QStringLiteral("arm_lower_R_TWIST1")},
        {QStringLiteral("valvebiped.bip01_r_bicep"), QStringLiteral("arm_upper_R_TWIST")},
        {QStringLiteral("valvebiped.bip01_r_shoulder"), QStringLiteral("arm_upper_R_TWIST1")},
        {QStringLiteral("valvebiped.bip01_r_trapezius"), QStringLiteral("scapula_R")},

        // Left leg
        {QStringLiteral("valvebiped.bip01_l_thigh"), QStringLiteral("leg_upper_L")},
        {QStringLiteral("valvebiped.bip01_l_calf"), QStringLiteral("leg_lower_L")},
        {QStringLiteral("valvebiped.bip01_l_foot"), QStringLiteral("ankle_L")},
        {QStringLiteral("valvebiped.bip01_l_toe0"), QStringLiteral("ball_L")},

        // Right leg
        {QStringLiteral("valvebiped.bip01_r_thigh"), QStringLiteral("leg_upper_R")},
        {QStringLiteral("valvebiped.bip01_r_calf"), QStringLiteral("leg_lower_R")},
        {QStringLiteral("valvebiped.bip01_r_foot"), QStringLiteral("ankle_R")},
        {QStringLiteral("valvebiped.bip01_r_toe0"), QStringLiteral("ball_R")},

        // Left fingers
        {QStringLiteral("valvebiped.bip01_l_finger0"), QStringLiteral("finger_thumb_0_L")},
        {QStringLiteral("valvebiped.bip01_l_finger01"), QStringLiteral("finger_thumb_1_L")},
        {QStringLiteral("valvebiped.bip01_l_finger02"), QStringLiteral("finger_thumb_2_L")},
        {QStringLiteral("valvebiped.bip01_l_finger1"), QStringLiteral("finger_index_0_L")},
        {QStringLiteral("valvebiped.bip01_l_finger11"), QStringLiteral("finger_index_1_L")},
        {QStringLiteral("valvebiped.bip01_l_finger12"), QStringLiteral("finger_index_2_L")},
        {QStringLiteral("valvebiped.bip01_l_finger2"), QStringLiteral("finger_middle_0_L")},
        {QStringLiteral("valvebiped.bip01_l_finger21"), QStringLiteral("finger_middle_1_L")},
        {QStringLiteral("valvebiped.bip01_l_finger22"), QStringLiteral("finger_middle_2_L")},
        {QStringLiteral("valvebiped.bip01_l_finger3"), QStringLiteral("finger_ring_0_L")},
        {QStringLiteral("valvebiped.bip01_l_finger31"), QStringLiteral("finger_ring_1_L")},
        {QStringLiteral("valvebiped.bip01_l_finger32"), QStringLiteral("finger_ring_2_L")},
        {QStringLiteral("valvebiped.bip01_l_finger4"), QStringLiteral("finger_pinky_0_L")},
        {QStringLiteral("valvebiped.bip01_l_finger41"), QStringLiteral("finger_pinky_1_L")},
        {QStringLiteral("valvebiped.bip01_l_finger42"), QStringLiteral("finger_pinky_2_L")},

        // Right fingers
        {QStringLiteral("valvebiped.bip01_r_finger0"), QStringLiteral("finger_thumb_0_R")},
        {QStringLiteral("valvebiped.bip01_r_finger01"), QStringLiteral("finger_thumb_1_R")},
        {QStringLiteral("valvebiped.bip01_r_finger02"), QStringLiteral("finger_thumb_2_R")},
        {QStringLiteral("valvebiped.bip01_r_finger1"), QStringLiteral("finger_index_0_R")},
        {QStringLiteral("valvebiped.bip01_r_finger11"), QStringLiteral("finger_index_1_R")},
        {QStringLiteral("valvebiped.bip01_r_finger12"), QStringLiteral("finger_index_2_R")},
        {QStringLiteral("valvebiped.bip01_r_finger2"), QStringLiteral("finger_middle_0_R")},
        {QStringLiteral("valvebiped.bip01_r_finger21"), QStringLiteral("finger_middle_1_R")},
        {QStringLiteral("valvebiped.bip01_r_finger22"), QStringLiteral("finger_middle_2_R")},
        {QStringLiteral("valvebiped.bip01_r_finger3"), QStringLiteral("finger_ring_0_R")},
        {QStringLiteral("valvebiped.bip01_r_finger31"), QStringLiteral("finger_ring_1_R")},
        {QStringLiteral("valvebiped.bip01_r_finger32"), QStringLiteral("finger_ring_2_R")},
        {QStringLiteral("valvebiped.bip01_r_finger4"), QStringLiteral("finger_pinky_0_R")},
        {QStringLiteral("valvebiped.bip01_r_finger41"), QStringLiteral("finger_pinky_1_R")},
        {QStringLiteral("valvebiped.bip01_r_finger42"), QStringLiteral("finger_pinky_2_R")},

        // Weapon bone
        {QStringLiteral("valvebiped.weapon_bone"), QStringLiteral("wpn")},
        {QStringLiteral("weapon_bone"), QStringLiteral("wpn")},
    };
    return kMap;
}

std::vector<bool> computeBoneSkinUsage(const ModelAsset& asset)
{
    std::vector<bool> used(static_cast<size_t>(asset.bones.size()), false);
    for (const ModelBodyPart& bp : asset.bodyParts) {
        for (const ModelSubModel& sm : bp.subModels) {
            for (const ModelLod& lod : sm.lods) {
                for (const ModelMesh& mesh : lod.meshes) {
                    for (const ModelVertex& v : mesh.vertices) {
                        const int nb = std::clamp(v.numBones, 0, 4);
                        for (int k = 0; k < nb; ++k) {
                            const int bi = v.boneIndices[static_cast<size_t>(k)];
                            if (bi >= 0 && bi < asset.bones.size() &&
                                v.boneWeights[static_cast<size_t>(k)] > 1e-5f) {
                                used[static_cast<size_t>(bi)] = true;
                            }
                        }
                    }
                }
            }
        }
    }
    return used;
}

void remapAuxiliaryBoneReferences(
    ModelAsset& asset,
    const std::vector<int>& oldToNewBone,
    const QHash<QString, int>& oldNameLowerToIdx,
    int& remappedJiggleCount)
{
    const auto resolveNewIndex = [&](int oldIdx, const QString& oldName) -> int {
        if (oldIdx >= 0 && oldIdx < static_cast<int>(oldToNewBone.size()) &&
            oldToNewBone[static_cast<size_t>(oldIdx)] >= 0) {
            return oldToNewBone[static_cast<size_t>(oldIdx)];
        }
        auto it = oldNameLowerToIdx.constFind(oldName.toLower());
        if (it != oldNameLowerToIdx.constEnd()) {
            const int idx = it.value();
            if (idx >= 0 && idx < static_cast<int>(oldToNewBone.size())) {
                return oldToNewBone[static_cast<size_t>(idx)];
            }
        }
        return -1;
    };

    remappedJiggleCount = 0;
    for (ModelJiggleBone& jb : asset.jiggleBones) {
        const int newIdx = resolveNewIndex(jb.boneIndex, jb.boneName);
        if (newIdx >= 0 && newIdx < asset.bones.size()) {
            jb.boneIndex = newIdx;
            jb.boneName = asset.bones[newIdx].name;
            asset.bones[newIdx].doNotDiscard = true;
            ++remappedJiggleCount;
        }
    }

    for (ModelAttachment& att : asset.attachments) {
        const int newIdx = resolveNewIndex(att.parentBoneIndex, att.parentBoneName);
        if (newIdx >= 0 && newIdx < asset.bones.size()) {
            att.parentBoneIndex = newIdx;
            att.parentBoneName = asset.bones[newIdx].name;
        }
    }

    for (ModelHitboxSet& set : asset.hitboxSets) {
        for (ModelHitbox& hb : set.hitboxes) {
            const int newIdx = resolveNewIndex(hb.boneIndex, hb.boneName);
            if (newIdx >= 0 && newIdx < asset.bones.size()) {
                hb.boneIndex = newIdx;
                hb.boneName = asset.bones[newIdx].name;
            }
        }
    }

    for (ModelPhysicsSolid& solid : asset.physics.solids) {
        const int newIdx = resolveNewIndex(solid.parentBoneIndex, solid.parentBoneName);
        if (newIdx >= 0 && newIdx < asset.bones.size()) {
            solid.parentBoneIndex = newIdx;
            solid.parentBoneName = asset.bones[newIdx].name;
        }
        for (ModelPhysicsHull& hull : solid.hulls) {
            if (hull.boneIndex >= 0 && hull.boneIndex < static_cast<int>(oldToNewBone.size()) &&
                oldToNewBone[static_cast<size_t>(hull.boneIndex)] >= 0) {
                hull.boneIndex = oldToNewBone[static_cast<size_t>(hull.boneIndex)];
            }
        }
    }

    for (ModelRagdollConstraint& rc : asset.physics.ragdollConstraints) {
        const int pIdx = resolveNewIndex(-1, rc.parentBoneName);
        if (pIdx >= 0 && pIdx < asset.bones.size()) {
            rc.parentBoneName = asset.bones[pIdx].name;
        }
        const int cIdx = resolveNewIndex(-1, rc.childBoneName);
        if (cIdx >= 0 && cIdx < asset.bones.size()) {
            rc.childBoneName = asset.bones[cIdx].name;
        }
    }
}

QString makeUniqueBoneName(const QString& baseName, QSet<QString>& usedLowerNames)
{
    QString candidate = baseName;
    if (!usedLowerNames.contains(candidate.toLower())) {
        usedLowerNames.insert(candidate.toLower());
        return candidate;
    }
    for (int suffix = 1; suffix < 10000; ++suffix) {
        candidate = QStringLiteral("%1_%2").arg(baseName).arg(suffix);
        if (!usedLowerNames.contains(candidate.toLower())) {
            usedLowerNames.insert(candidate.toLower());
            return candidate;
        }
    }
    return baseName;
}

ModelBoneConstraint buildDriveConstraint(
    const QString& cs2BoneName,
    const QString& targetBoneName,
    const Transformd& cs2World,
    const Transformd& targetWorld,
    bool useParentConstraint)
{
    const Transformd delta = transformRelative(cs2World, targetWorld);

    ModelBoneConstraint c;
    c.kind = useParentConstraint ? ModelBoneConstraintKind::Parent : ModelBoneConstraintKind::Orient;
    c.name = QStringLiteral("drive_%1").arg(targetBoneName);
    c.constrainedBone = targetBoneName;
    c.parentBone = cs2BoneName;
    c.weight = 1.0f;
    c.translationOffset = {
        static_cast<float>(delta.pos.x),
        static_cast<float>(delta.pos.y),
        static_cast<float>(delta.pos.z),
    };
    c.rotationOffsetXyzDeg = quatToEulerXyzDeg(delta.quat);
    return c;
}

} // namespace

// ============================================================================
// Public API
// ============================================================================

SourceRigKind CharacterRigRetargeter::detectSourceRig(const ModelAsset& asset)
{
    if (asset.bones.size() < 8) {
        return SourceRigKind::Unknown;
    }

    static const QSet<QString> kCsgoMarkers = {
        QStringLiteral("pelvis"),
        QStringLiteral("spine_0"),
        QStringLiteral("spine_1"),
        QStringLiteral("neck_0"),
        QStringLiteral("head_0"),
        QStringLiteral("arm_upper_l"),
        QStringLiteral("arm_lower_l"),
        QStringLiteral("hand_l"),
        QStringLiteral("leg_upper_l"),
        QStringLiteral("leg_lower_l"),
        QStringLiteral("ankle_l"),
    };

    static const QSet<QString> kValveBipedMarkers = {
        QStringLiteral("valvebiped.bip01_pelvis"),
        QStringLiteral("valvebiped.bip01_spine"),
        QStringLiteral("valvebiped.bip01_spine1"),
        QStringLiteral("valvebiped.bip01_head1"),
        QStringLiteral("valvebiped.bip01_l_upperarm"),
        QStringLiteral("valvebiped.bip01_l_forearm"),
        QStringLiteral("valvebiped.bip01_l_hand"),
        QStringLiteral("valvebiped.bip01_l_thigh"),
        QStringLiteral("valvebiped.bip01_l_calf"),
        QStringLiteral("valvebiped.bip01_l_foot"),
    };

    int csgoHits = 0;
    int bipedHits = 0;
    for (const ModelBone& b : asset.bones) {
        const QString lower = b.name.toLower();
        if (kCsgoMarkers.contains(lower)) {
            ++csgoHits;
        }
        if (kValveBipedMarkers.contains(lower)) {
            ++bipedHits;
        }
    }

    if (csgoHits >= 4 && csgoHits >= bipedHits) {
        return SourceRigKind::CsgoOfficial;
    }
    if (bipedHits >= 4) {
        return SourceRigKind::ValveBiped;
    }
    return SourceRigKind::Unknown;
}

Core::Result<CharacterRigRetargetReport> CharacterRigRetargeter::retarget(
    ModelAsset& asset,
    const Cs2OfficialSkeleton& officialSkeleton,
    CharacterRigMode mode)
{
    CharacterRigRetargetReport report;
    report.appliedMode = mode;

    if (mode == CharacterRigMode::Off) {
        return Core::Result<CharacterRigRetargetReport>::success(std::move(report));
    }

    if (!officialSkeleton.isValid()) {
        return Core::Result<CharacterRigRetargetReport>::failure(
            Core::Error::ErrorCode::InvalidArgument,
            QCoreApplication::translate("CharacterRigRetargeter", "Official CS2 86-bone skeleton is not loaded or invalid."));
    }

    report.detectedRig = detectSourceRig(asset);
    if (report.detectedRig == SourceRigKind::Unknown) {
        const QString warn = QCoreApplication::translate(
            "CharacterRigRetargeter",
            "Skipping character rig retargeting: model '%1' does not match CS:GO or ValveBiped character skeleton.")
                                 .arg(asset.canonicalModelPath);
        report.warnings.push_back(warn);
        asset.warnings.push_back(warn);
        return Core::Result<CharacterRigRetargetReport>::success(std::move(report));
    }

    // Step 1: Space & orientation normalization
    if (report.detectedRig == SourceRigKind::ValveBiped) {
        alignValveBipedToCs2ForwardX(asset);
    } else if (report.detectedRig == SourceRigKind::CsgoOfficial) {
        const std::vector<Transformd> preWorld = computeWorldTransforms(asset.bones);
        bool isYup = false;
        for (int i = 0; i < asset.bones.size(); ++i) {
            if (asset.bones[i].name.compare(QLatin1String("pelvis"), Qt::CaseInsensitive) == 0) {
                const Vec3d& p = preWorld[static_cast<size_t>(i)].pos;
                if (std::abs(p.y) > std::abs(p.z) && p.y > 10.0) {
                    isYup = true;
                }
                break;
            }
        }
        if (isYup) {
            alignCsgoYupToCs2Zup(asset);
        } else {
            recomputeDerivedBoneFields(asset.bones);
        }
    } else {
        recomputeDerivedBoneFields(asset.bones);
    }

    // Build lookup tables for CS2 official 86 bones
    QHash<QString, int> cs2NameLowerToIdx;
    cs2NameLowerToIdx.reserve(officialSkeleton.bones.size());
    for (int i = 0; i < officialSkeleton.bones.size(); ++i) {
        cs2NameLowerToIdx.insert(officialSkeleton.bones[i].name.toLower(), i);
    }
    const std::vector<Transformd> cs2World = computeWorldTransforms(officialSkeleton.bones);

    const QHash<QString, QString>& rigMap =
        (report.detectedRig == SourceRigKind::CsgoOfficial) ? csgoToCs2Map() : valveBipedToCs2Map();

    const int oldBoneCount = asset.bones.size();
    const QVector<ModelBone> oldBones = asset.bones;
    const std::vector<Transformd> oldWorld = computeWorldTransforms(oldBones);
    const std::vector<bool> boneHasWeight = computeBoneSkinUsage(asset);

    QHash<QString, int> oldNameLowerToIdx;
    oldNameLowerToIdx.reserve(oldBoneCount);
    std::vector<int> oldToCs2Idx(static_cast<size_t>(oldBoneCount), -1);
    std::vector<std::vector<int>> oldChildren(static_cast<size_t>(oldBoneCount));

    for (int i = 0; i < oldBoneCount; ++i) {
        const QString lower = oldBones[i].name.toLower();
        oldNameLowerToIdx.insert(lower, i);
        auto mapIt = rigMap.constFind(lower);
        if (mapIt != rigMap.constEnd()) {
            auto cs2It = cs2NameLowerToIdx.constFind(mapIt.value().toLower());
            if (cs2It != cs2NameLowerToIdx.constEnd()) {
                oldToCs2Idx[static_cast<size_t>(i)] = cs2It.value();
                ++report.mappedBoneCount;
            }
        }
        const int p = oldBones[i].parentIndex;
        if (p >= 0 && p < oldBoneCount && p != i) {
            oldChildren[static_cast<size_t>(p)].push_back(i);
        }
    }

    auto findNearestMappedCs2Ancestor = [&](int oldIdx) -> int {
        int walk = oldBones[oldIdx].parentIndex;
        int safety = 0;
        while (walk >= 0 && walk < oldBoneCount && safety < oldBoneCount) {
            if (oldToCs2Idx[static_cast<size_t>(walk)] >= 0) {
                return oldToCs2Idx[static_cast<size_t>(walk)];
            }
            walk = oldBones[walk].parentIndex;
            ++safety;
        }
        return 1; // Fallback to CS2 pelvis (index 1)
    };

    // ========================================================================
    // MODE A: ConstraintDrive (Dual-Skeleton Constraint-Driven Rig)
    // ========================================================================
    if (mode == CharacterRigMode::ConstraintDrive) {
        // Detect zero-weight S1 official driver bones whose direct children are custom bones
        std::vector<bool> stripDriverBone(static_cast<size_t>(oldBoneCount), false);
        std::vector<int> customDrivenByCs2Idx(static_cast<size_t>(oldBoneCount), -1);

        for (int i = 0; i < oldBoneCount; ++i) {
            const int cs2Idx = oldToCs2Idx[static_cast<size_t>(i)];
            if (cs2Idx < 0 || boneHasWeight[static_cast<size_t>(i)]) {
                continue;
            }
            bool hasCustomChild = false;
            bool hasWeightedMappedChild = false;
            for (int child : oldChildren[static_cast<size_t>(i)]) {
                if (oldToCs2Idx[static_cast<size_t>(child)] < 0) {
                    hasCustomChild = true;
                } else if (boneHasWeight[static_cast<size_t>(child)]) {
                    hasWeightedMappedChild = true;
                }
            }
            if (hasCustomChild && !hasWeightedMappedChild) {
                stripDriverBone[static_cast<size_t>(i)] = true;
                report.hadDualSkeletonDriverLayer = true;
                ++report.strippedDriverBoneCount;
                for (int child : oldChildren[static_cast<size_t>(i)]) {
                    if (oldToCs2Idx[static_cast<size_t>(child)] < 0) {
                        customDrivenByCs2Idx[static_cast<size_t>(child)] = cs2Idx;
                    }
                }
            }
        }

        // Start new bone list with CS2 official 86 bones
        QVector<ModelBone> newBones = officialSkeleton.bones;
        QSet<QString> usedLowerNames;
        usedLowerNames.reserve(newBones.size() + oldBoneCount);
        for (const ModelBone& b : newBones) {
            usedLowerNames.insert(b.name.toLower());
        }

        std::vector<int> oldToNewBone(static_cast<size_t>(oldBoneCount), -1);
        for (int i = 0; i < oldBoneCount; ++i) {
            if (stripDriverBone[static_cast<size_t>(i)]) {
                // Redirect any auxiliary references (e.g. attachment/hitbox) to the CS2 bone
                oldToNewBone[static_cast<size_t>(i)] = oldToCs2Idx[static_cast<size_t>(i)];
                continue;
            }

            ModelBone kept = oldBones[i];
            kept.isOfficialCs2Bone = false;
            kept.doNotDiscard = true;

            if (usedLowerNames.contains(kept.name.toLower())) {
                kept.name = makeUniqueBoneName(QStringLiteral("s1_") + kept.name, usedLowerNames);
            } else {
                usedLowerNames.insert(kept.name.toLower());
            }

            const int newIdx = newBones.size();
            oldToNewBone[static_cast<size_t>(i)] = newIdx;
            newBones.push_back(std::move(kept));

            if (oldToCs2Idx[static_cast<size_t>(i)] < 0) {
                ++report.preservedCustomBoneCount;
            }
        }

        // Fix parent indices and local transforms for kept bones so world bind pose is exact
        const Transformd& rootMotionWorld = cs2World[0];
        for (int i = 0; i < oldBoneCount; ++i) {
            if (stripDriverBone[static_cast<size_t>(i)]) {
                continue;
            }
            const int newIdx = oldToNewBone[static_cast<size_t>(i)];
            const int oldParent = oldBones[i].parentIndex;

            int newParent = 0; // root_motion
            if (oldParent >= 0 && oldParent < oldBoneCount && !stripDriverBone[static_cast<size_t>(oldParent)]) {
                newParent = oldToNewBone[static_cast<size_t>(oldParent)];
            }
            newBones[newIdx].parentIndex = newParent;

            // If reparented to root_motion (previously root or under a stripped driver), recompute local transform
            if (newParent == 0) {
                const Transformd localRel = transformRelative(rootMotionWorld, oldWorld[static_cast<size_t>(i)]);
                newBones[newIdx].pos = {
                    static_cast<float>(localRel.pos.x),
                    static_cast<float>(localRel.pos.y),
                    static_cast<float>(localRel.pos.z),
                };
                newBones[newIdx].quat = {
                    static_cast<float>(localRel.quat.x),
                    static_cast<float>(localRel.quat.y),
                    static_cast<float>(localRel.quat.z),
                    static_cast<float>(localRel.quat.w),
                };
            }
        }

        recomputeDerivedBoneFields(newBones);

        // Remap mesh vertex skin indices to newBones
        for (ModelBodyPart& bp : asset.bodyParts) {
            for (ModelSubModel& sm : bp.subModels) {
                for (ModelLod& lod : sm.lods) {
                    for (ModelMesh& mesh : lod.meshes) {
                        for (ModelVertex& v : mesh.vertices) {
                            const int nb = std::clamp(v.numBones, 0, 4);
                            for (int k = 0; k < nb; ++k) {
                                const int oldBi = v.boneIndices[static_cast<size_t>(k)];
                                if (oldBi >= 0 && oldBi < oldBoneCount &&
                                    oldToNewBone[static_cast<size_t>(oldBi)] >= 0) {
                                    v.boneIndices[static_cast<size_t>(k)] = oldToNewBone[static_cast<size_t>(oldBi)];
                                }
                            }
                        }
                    }
                }
            }
        }

        // Emit drive constraints (CS2 official bone -> kept target bone)
        QVector<ModelBoneConstraint> constraints = officialSkeleton.constraints;
        QSet<int> constrainedNewBones;

        for (int i = 0; i < oldBoneCount; ++i) {
            if (stripDriverBone[static_cast<size_t>(i)]) {
                continue;
            }
            const int newIdx = oldToNewBone[static_cast<size_t>(i)];
            if (constrainedNewBones.contains(newIdx)) {
                continue;
            }

            int cs2DriverIdx = oldToCs2Idx[static_cast<size_t>(i)];
            if (cs2DriverIdx < 0) {
                cs2DriverIdx = customDrivenByCs2Idx[static_cast<size_t>(i)];
            }
            if (cs2DriverIdx < 0) {
                continue;
            }

            const QString& cs2Name = officialSkeleton.bones[cs2DriverIdx].name;
            const bool isPelvis = (cs2DriverIdx == 1); // pelvis uses Parent (pos+rot), all others Orient (rot-only)
            constraints.push_back(buildDriveConstraint(
                cs2Name,
                newBones[newIdx].name,
                cs2World[static_cast<size_t>(cs2DriverIdx)],
                oldWorld[static_cast<size_t>(i)],
                isPelvis));
            constrainedNewBones.insert(newIdx);
            ++report.emittedConstraintCount;
        }

        asset.bones = std::move(newBones);
        asset.primaryRootBoneName = QStringLiteral("root_motion");
        asset.boneConstraints = std::move(constraints);
        asset.animGraph2Bindings = officialSkeleton.animGraphs;
        asset.nmSkeletonBindings = officialSkeleton.nmSkeletons;
        asset.sequences.clear();

        remapAuxiliaryBoneReferences(asset, oldToNewBone, oldNameLowerToIdx, report.remappedJiggleBoneCount);
        report.retargeted = true;
        return Core::Result<CharacterRigRetargetReport>::success(std::move(report));
    }

    // ========================================================================
    // MODE B: DirectRebind (Remap Skin Weights Directly to CS2 86 Bones)
    // ========================================================================
    QSet<int> jiggleOldIndices;
    for (const ModelJiggleBone& jb : asset.jiggleBones) {
        if (jb.boneIndex >= 0 && jb.boneIndex < oldBoneCount) {
            jiggleOldIndices.insert(jb.boneIndex);
        } else {
            auto it = oldNameLowerToIdx.constFind(jb.boneName.toLower());
            if (it != oldNameLowerToIdx.constEnd()) {
                jiggleOldIndices.insert(it.value());
            }
        }
    }

    // Determine which unmapped custom bones must be kept (weighted, jiggle, or ancestor of kept custom bone)
    std::vector<bool> keepCustomBone(static_cast<size_t>(oldBoneCount), false);
    for (int i = 0; i < oldBoneCount; ++i) {
        if (oldToCs2Idx[static_cast<size_t>(i)] < 0 &&
            (boneHasWeight[static_cast<size_t>(i)] || jiggleOldIndices.contains(i))) {
            int walk = i;
            int safety = 0;
            while (walk >= 0 && walk < oldBoneCount && oldToCs2Idx[static_cast<size_t>(walk)] < 0 && safety < oldBoneCount) {
                keepCustomBone[static_cast<size_t>(walk)] = true;
                walk = oldBones[walk].parentIndex;
                ++safety;
            }
        }
    }

    QVector<ModelBone> newBones = officialSkeleton.bones;
    QSet<QString> usedLowerNames;
    usedLowerNames.reserve(newBones.size() + oldBoneCount);
    for (const ModelBone& b : newBones) {
        usedLowerNames.insert(b.name.toLower());
    }

    std::vector<int> oldToNewBone(static_cast<size_t>(oldBoneCount), -1);

    // First map all directly mapped bones to CS2 0..85
    for (int i = 0; i < oldBoneCount; ++i) {
        if (oldToCs2Idx[static_cast<size_t>(i)] >= 0) {
            oldToNewBone[static_cast<size_t>(i)] = oldToCs2Idx[static_cast<size_t>(i)];
        }
    }

    // Append kept custom bones (hair/skirt/tail/accessories)
    for (int i = 0; i < oldBoneCount; ++i) {
        if (!keepCustomBone[static_cast<size_t>(i)]) {
            continue;
        }
        ModelBone custom = oldBones[i];
        custom.isOfficialCs2Bone = false;
        custom.doNotDiscard = true;
        if (usedLowerNames.contains(custom.name.toLower())) {
            custom.name = makeUniqueBoneName(QStringLiteral("custom_") + custom.name, usedLowerNames);
        } else {
            usedLowerNames.insert(custom.name.toLower());
        }
        const int newIdx = newBones.size();
        oldToNewBone[static_cast<size_t>(i)] = newIdx;
        newBones.push_back(std::move(custom));
        ++report.preservedCustomBoneCount;
    }

    // Map any remaining unmapped, unweighted helper bones to their nearest mapped CS2 ancestor
    for (int i = 0; i < oldBoneCount; ++i) {
        if (oldToNewBone[static_cast<size_t>(i)] < 0) {
            oldToNewBone[static_cast<size_t>(i)] = findNearestMappedCs2Ancestor(i);
        }
    }

    // Reparent kept custom bones under their kept parent or nearest CS2 official bone,
    // recomputing local transforms relative to the new parent's world bind pose.
    for (int i = 0; i < oldBoneCount; ++i) {
        if (!keepCustomBone[static_cast<size_t>(i)]) {
            continue;
        }
        const int newIdx = oldToNewBone[static_cast<size_t>(i)];
        const int oldParent = oldBones[i].parentIndex;
        int newParent = findNearestMappedCs2Ancestor(i);
        bool parentIsCs2 = true;

        if (oldParent >= 0 && oldParent < oldBoneCount && keepCustomBone[static_cast<size_t>(oldParent)]) {
            newParent = oldToNewBone[static_cast<size_t>(oldParent)];
            parentIsCs2 = false;
        }

        newBones[newIdx].parentIndex = newParent;
        if (parentIsCs2) {
            const Transformd localRel = transformRelative(
                cs2World[static_cast<size_t>(newParent)],
                oldWorld[static_cast<size_t>(i)]);
            newBones[newIdx].pos = {
                static_cast<float>(localRel.pos.x),
                static_cast<float>(localRel.pos.y),
                static_cast<float>(localRel.pos.z),
            };
            newBones[newIdx].quat = {
                static_cast<float>(localRel.quat.x),
                static_cast<float>(localRel.quat.y),
                static_cast<float>(localRel.quat.z),
                static_cast<float>(localRel.quat.w),
            };
        }
    }

    recomputeDerivedBoneFields(newBones);

    // Remap and renormalize mesh skin weights to newBones
    for (ModelBodyPart& bp : asset.bodyParts) {
        for (ModelSubModel& sm : bp.subModels) {
            for (ModelLod& lod : sm.lods) {
                for (ModelMesh& mesh : lod.meshes) {
                    for (ModelVertex& v : mesh.vertices) {
                        const int nb = std::clamp(v.numBones, 0, 4);
                        if (nb == 0) {
                            continue;
                        }

                        std::array<std::pair<int, float>, 4> merged{};
                        int mergedCount = 0;

                        for (int k = 0; k < nb; ++k) {
                            const int oldBi = v.boneIndices[static_cast<size_t>(k)];
                            const float w = v.boneWeights[static_cast<size_t>(k)];
                            if (w <= 0.0f) {
                                continue;
                            }
                            const int newBi = (oldBi >= 0 && oldBi < oldBoneCount)
                                ? oldToNewBone[static_cast<size_t>(oldBi)]
                                : 1;

                            bool found = false;
                            for (int m = 0; m < mergedCount; ++m) {
                                if (merged[static_cast<size_t>(m)].first == newBi) {
                                    merged[static_cast<size_t>(m)].second += w;
                                    found = true;
                                    break;
                                }
                            }
                            if (!found && mergedCount < 4) {
                                merged[static_cast<size_t>(mergedCount++)] = {newBi, w};
                            }
                        }

                        std::sort(
                            merged.begin(),
                            merged.begin() + mergedCount,
                            [](const auto& a, const auto& b) { return a.second > b.second; });

                        float sum = 0.0f;
                        for (int m = 0; m < mergedCount; ++m) {
                            sum += merged[static_cast<size_t>(m)].second;
                        }

                        v.boneIndices = {0, 0, 0, 0};
                        v.boneWeights = {0.0f, 0.0f, 0.0f, 0.0f};
                        v.numBones = mergedCount;
                        for (int m = 0; m < mergedCount; ++m) {
                            v.boneIndices[static_cast<size_t>(m)] = merged[static_cast<size_t>(m)].first;
                            v.boneWeights[static_cast<size_t>(m)] = (sum > 1e-6f)
                                ? (merged[static_cast<size_t>(m)].second / sum)
                                : (m == 0 ? 1.0f : 0.0f);
                        }
                    }
                }
            }
        }
    }

    asset.bones = std::move(newBones);
    asset.primaryRootBoneName = QStringLiteral("root_motion");
    asset.boneConstraints = officialSkeleton.constraints;
    asset.animGraph2Bindings = officialSkeleton.animGraphs;
    asset.nmSkeletonBindings = officialSkeleton.nmSkeletons;
    asset.sequences.clear();

    remapAuxiliaryBoneReferences(asset, oldToNewBone, oldNameLowerToIdx, report.remappedJiggleBoneCount);
    report.retargeted = true;
    return Core::Result<CharacterRigRetargetReport>::success(std::move(report));
}

} // namespace Domain::Model
