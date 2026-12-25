#pragma once

#include <QVector>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "Domain/Model/ModelTypes.h"

namespace Domain::Model::Internal {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kRadToDeg = 180.0 / kPi;
inline constexpr double kDegToRad = kPi / 180.0;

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

using Mat3 = std::array<std::array<double, 3>, 3>;
using Mat4 = std::array<std::array<double, 4>, 4>;

inline Vec3d vecAdd(const Vec3d& a, const Vec3d& b) noexcept
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Vec3d vecSub(const Vec3d& a, const Vec3d& b) noexcept
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline Quatd quatNormalize(const Quatd& q) noexcept
{
    const double len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len < 1e-12) {
        return {0.0, 0.0, 0.0, 1.0};
    }
    const double inv = 1.0 / len;
    return {q.x * inv, q.y * inv, q.z * inv, q.w * inv};
}

inline Quatd quatConj(const Quatd& q) noexcept
{
    return {-q.x, -q.y, -q.z, q.w};
}

inline Quatd quatMul(const Quatd& a, const Quatd& b) noexcept
{
    return {
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

inline Vec3d quatRotateVec(const Quatd& q, const Vec3d& v) noexcept
{
    const Quatd qv{v.x, v.y, v.z, 0.0};
    const Quatd r = quatMul(quatMul(q, qv), quatConj(q));
    return {r.x, r.y, r.z};
}

inline Transformd transformCompose(const Transformd& parent, const Transformd& local) noexcept
{
    return {
        vecAdd(parent.pos, quatRotateVec(parent.quat, local.pos)),
        quatNormalize(quatMul(parent.quat, local.quat)),
    };
}

inline Transformd transformRelative(const Transformd& parentWorld, const Transformd& childWorld) noexcept
{
    const Quatd invQ = quatConj(quatNormalize(parentWorld.quat));
    Quatd relQ = quatNormalize(quatMul(invQ, childWorld.quat));
    if (relQ.w < 0.0) {
        relQ = {-relQ.x, -relQ.y, -relQ.z, -relQ.w};
    }
    const Vec3d relP = quatRotateVec(invQ, vecSub(childWorld.pos, parentWorld.pos));
    return {relP, relQ};
}

inline Mat3 quatToMat3(const Quatd& qIn) noexcept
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

    return {{
        {1.0 - 2.0 * (yy + zz), 2.0 * (xy - wz),       2.0 * (xz + wy)},
        {2.0 * (xy + wz),       1.0 - 2.0 * (xx + zz), 2.0 * (yz - wx)},
        {2.0 * (xz - wy),       2.0 * (yz + wx),       1.0 - 2.0 * (xx + yy)},
    }};
}

inline Mat3 quatToMat3(const std::array<float, 4>& q) noexcept
{
    return quatToMat3(Quatd{q[0], q[1], q[2], q[3]});
}

inline std::array<double, 3> mat3ToEulerXyzRad(const Mat3& m) noexcept
{
    const double sy = std::clamp(-m[2][0], -1.0, 1.0);
    const double ry = std::asin(sy);
    double rx = 0.0;
    double rz = 0.0;
    if (std::abs(m[2][0]) < 0.999999) {
        rx = std::atan2(m[2][1], m[2][2]);
        rz = std::atan2(m[1][0], m[0][0]);
    } else {
        rx = std::atan2(-m[1][2], m[1][1]);
        rz = 0.0;
    }
    return {rx, ry, rz};
}

inline std::array<double, 3> mat3ToEulerXyzDeg(const Mat3& m) noexcept
{
    const auto rad = mat3ToEulerXyzRad(m);
    return {rad[0] * kRadToDeg, rad[1] * kRadToDeg, rad[2] * kRadToDeg};
}

inline std::array<float, 3> quatToEulerXyzRad(const Quatd& q) noexcept
{
    const auto rad = mat3ToEulerXyzRad(quatToMat3(q));
    return {static_cast<float>(rad[0]), static_cast<float>(rad[1]), static_cast<float>(rad[2])};
}

inline std::array<double, 3> quatToEulerXyzDegD(const std::array<float, 4>& q) noexcept
{
    return mat3ToEulerXyzDeg(quatToMat3(q));
}

inline std::array<float, 3> quatToEulerXyzDeg(const Quatd& q) noexcept
{
    const auto deg = mat3ToEulerXyzDeg(quatToMat3(q));
    return {static_cast<float>(deg[0]), static_cast<float>(deg[1]), static_cast<float>(deg[2])};
}

inline std::array<float, 3> quatToEulerXyzDeg(const std::array<float, 4>& q) noexcept
{
    return quatToEulerXyzDeg(Quatd{q[0], q[1], q[2], q[3]});
}

inline std::array<float, 3> quatToQAngleDeg(const std::array<float, 4>& q) noexcept
{
    // Source QAngle order: [pitch (Y), yaw (Z), roll (X)] in degrees
    const auto deg = mat3ToEulerXyzDeg(quatToMat3(q));
    return {static_cast<float>(deg[1]), static_cast<float>(deg[2]), static_cast<float>(deg[0])};
}

inline Quatd eulerXyzRadToQuat(double rx, double ry, double rz) noexcept
{
    const double cx = std::cos(rx * 0.5);
    const double sx = std::sin(rx * 0.5);
    const double cy = std::cos(ry * 0.5);
    const double sy = std::sin(ry * 0.5);
    const double cz = std::cos(rz * 0.5);
    const double sz = std::sin(rz * 0.5);

    return {
        sx * cy * cz - cx * sy * sz,
        cx * sy * cz + sx * cy * sz,
        cx * cy * sz - sx * sy * cz,
        cx * cy * cz + sx * sy * sz,
    };
}

inline Quatd eulerXyzDegToQuat(const std::array<float, 3>& deg) noexcept
{
    return quatNormalize(eulerXyzRadToQuat(
        static_cast<double>(deg[0]) * kDegToRad,
        static_cast<double>(deg[1]) * kDegToRad,
        static_cast<double>(deg[2]) * kDegToRad));
}

template <typename Scalar>
inline std::array<Scalar, 3> unwrapEulerDeg(
    const std::array<Scalar, 3>& prevDeg,
    const std::array<Scalar, 3>& curDeg) noexcept
{
    std::array<Scalar, 3> out = curDeg;
    for (std::size_t i = 0; i < 3; ++i) {
        while (out[i] - prevDeg[i] > static_cast<Scalar>(180.0)) {
            out[i] -= static_cast<Scalar>(360.0);
        }
        while (out[i] - prevDeg[i] < static_cast<Scalar>(-180.0)) {
            out[i] += static_cast<Scalar>(360.0);
        }
    }
    return out;
}

inline Mat4 mat4Identity() noexcept
{
    return {{
        {1.0, 0.0, 0.0, 0.0},
        {0.0, 1.0, 0.0, 0.0},
        {0.0, 0.0, 1.0, 0.0},
        {0.0, 0.0, 0.0, 1.0},
    }};
}

inline Mat4 mat4FromPosQuat(const std::array<float, 3>& pos, const std::array<float, 4>& q) noexcept
{
    const Mat3 m = quatToMat3(q);
    return {{
        {m[0][0], m[0][1], m[0][2], static_cast<double>(pos[0])},
        {m[1][0], m[1][1], m[1][2], static_cast<double>(pos[1])},
        {m[2][0], m[2][1], m[2][2], static_cast<double>(pos[2])},
        {0.0,     0.0,     0.0,     1.0},
    }};
}

inline Mat4 mat4Mul(const Mat4& a, const Mat4& b) noexcept
{
    Mat4 out{};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            double s = 0.0;
            for (int k = 0; k < 4; ++k) {
                s += a[i][k] * b[k][j];
            }
            out[i][j] = s;
        }
    }
    return out;
}

inline std::vector<double> mat4ToFbxColMajor(const Mat4& m)
{
    return {
        m[0][0], m[1][0], m[2][0], m[3][0],
        m[0][1], m[1][1], m[2][1], m[3][1],
        m[0][2], m[1][2], m[2][2], m[3][2],
        m[0][3], m[1][3], m[2][3], m[3][3],
    };
}

inline std::vector<Mat4> computeBoneWorldMatrices(const QVector<ModelBone>& bones)
{
    const int n = static_cast<int>(bones.size());
    std::vector<Mat4> world(static_cast<std::size_t>(n), mat4Identity());
    std::vector<std::uint8_t> state(static_cast<std::size_t>(n), 0);

    auto compute = [&](auto& self, int idx) -> const Mat4& {
        if (idx < 0 || idx >= n) {
            static const Mat4 kIdent = mat4Identity();
            return kIdent;
        }
        const auto u = static_cast<std::size_t>(idx);
        if (state[u] == 2) {
            return world[u];
        }
        if (state[u] == 1) {
            world[u] = mat4FromPosQuat(bones[idx].pos, bones[idx].quat);
            return world[u];
        }
        state[u] = 1;
        const Mat4 local = mat4FromPosQuat(bones[idx].pos, bones[idx].quat);
        const int parent = bones[idx].parentIndex;
        if (parent >= 0 && parent < n && parent != idx) {
            world[u] = mat4Mul(self(self, parent), local);
        } else {
            world[u] = local;
        }
        state[u] = 2;
        return world[u];
    };

    for (int i = 0; i < n; ++i) {
        compute(compute, i);
    }
    return world;
}

inline std::vector<Transformd> computeBoneWorldTransforms(const QVector<ModelBone>& bones)
{
    const int n = bones.size();
    std::vector<Transformd> world(static_cast<std::size_t>(n));
    std::vector<std::uint8_t> computed(static_cast<std::size_t>(n), 0);

    auto compute = [&](auto& self, int idx, int depth) -> Transformd {
        if (idx < 0 || idx >= n) {
            return {};
        }
        const auto u = static_cast<std::size_t>(idx);
        if (computed[u]) {
            return world[u];
        }
        const ModelBone& b = bones[idx];
        const Transformd local{
            {b.pos[0], b.pos[1], b.pos[2]},
            quatNormalize({b.quat[0], b.quat[1], b.quat[2], b.quat[3]}),
        };
        if (b.parentIndex >= 0 && b.parentIndex < n && b.parentIndex != idx && depth < n) {
            world[u] = transformCompose(self(self, b.parentIndex, depth + 1), local);
        } else {
            world[u] = local;
        }
        computed[u] = 1;
        return world[u];
    };

    for (int i = 0; i < n; ++i) {
        compute(compute, i, 0);
    }
    return world;
}

/**
 * @brief Normalizes bone quaternions, updates eulerRad, and recomputes 3x4 row-major inverse bind matrices (poseToBone).
 */
inline void recomputeBoneDerivedFields(QVector<ModelBone>& bones)
{
    const int n = bones.size();
    for (int i = 0; i < n; ++i) {
        ModelBone& b = bones[i];
        const Quatd localQ = quatNormalize({b.quat[0], b.quat[1], b.quat[2], b.quat[3]});
        b.quat = {
            static_cast<float>(localQ.x),
            static_cast<float>(localQ.y),
            static_cast<float>(localQ.z),
            static_cast<float>(localQ.w),
        };
        b.eulerRad = quatToEulerXyzRad(localQ);
    }

    const std::vector<Transformd> world = computeBoneWorldTransforms(bones);
    for (int i = 0; i < n; ++i) {
        ModelBone& b = bones[i];
        const Mat3 rot = quatToMat3(world[static_cast<std::size_t>(i)].quat);
        const Vec3d& wp = world[static_cast<std::size_t>(i)].pos;

        for (int row = 0; row < 3; ++row) {
            const double r0 = rot[0][row];
            const double r1 = rot[1][row];
            const double r2 = rot[2][row];
            b.poseToBone[static_cast<std::size_t>(row * 4 + 0)] = static_cast<float>(r0);
            b.poseToBone[static_cast<std::size_t>(row * 4 + 1)] = static_cast<float>(r1);
            b.poseToBone[static_cast<std::size_t>(row * 4 + 2)] = static_cast<float>(r2);
            b.poseToBone[static_cast<std::size_t>(row * 4 + 3)] =
                static_cast<float>(-(r0 * wp.x + r1 * wp.y + r2 * wp.z));
        }
    }
}

} // namespace Domain::Model::Internal
