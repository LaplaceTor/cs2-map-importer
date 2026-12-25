#pragma once

#include "Core/Binary/BinaryReader.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>

#include <QString>
#include <QStringView>

namespace Domain::Bsp::Internal {

inline constexpr double kDegToRad = 3.14159265358979323846 / 180.0;

struct Vector2f {
    float x = 0.0f;
    float y = 0.0f;

    static const Vector2f kNull;
    static const Vector2f kMaxValue;
    static const Vector2f kMinValue;

    constexpr Vector2f() noexcept = default;
    constexpr Vector2f(float xVal, float yVal) noexcept : x(xVal), y(yVal) {}

    constexpr float operator[](int index) const noexcept {
        return index == 0 ? x : (index == 1 ? y : 0.0f);
    }

    constexpr Vector2f with(int index, float val) const noexcept {
        return index == 0 ? Vector2f{val, y} : (index == 1 ? Vector2f{x, val} : *this);
    }

    constexpr Vector2f withX(float val) const noexcept { return Vector2f{val, y}; }
    constexpr Vector2f withY(float val) const noexcept { return Vector2f{x, val}; }

    constexpr Vector2f operator-() const noexcept { return Vector2f{-x, -y}; }

    constexpr Vector2f& operator+=(float v) noexcept {
        x += v;
        y += v;
        return *this;
    }

    constexpr Vector2f& operator+=(const Vector2f& that) noexcept {
        x += that.x;
        y += that.y;
        return *this;
    }

    constexpr Vector2f& operator-=(float v) noexcept {
        x -= v;
        y -= v;
        return *this;
    }

    constexpr Vector2f& operator-=(const Vector2f& that) noexcept {
        x -= that.x;
        y -= that.y;
        return *this;
    }

    constexpr Vector2f& operator*=(float s) noexcept {
        x *= s;
        y *= s;
        return *this;
    }

    constexpr Vector2f& operator*=(const Vector2f& that) noexcept {
        x *= that.x;
        y *= that.y;
        return *this;
    }

    friend constexpr Vector2f operator+(Vector2f lhs, float v) noexcept { return lhs += v; }
    friend constexpr Vector2f operator+(Vector2f lhs, const Vector2f& rhs) noexcept { return lhs += rhs; }
    friend constexpr Vector2f operator-(Vector2f lhs, float v) noexcept { return lhs -= v; }
    friend constexpr Vector2f operator-(Vector2f lhs, const Vector2f& rhs) noexcept { return lhs -= rhs; }
    friend constexpr Vector2f operator*(Vector2f lhs, float s) noexcept { return lhs *= s; }
    friend constexpr Vector2f operator*(float s, const Vector2f& rhs) noexcept { return rhs * s; }
    friend constexpr Vector2f operator*(Vector2f lhs, const Vector2f& rhs) noexcept { return lhs *= rhs; }

    constexpr float dot(const Vector2f& that) const noexcept { return x * that.x + y * that.y; }
    constexpr float cross(const Vector2f& that) const noexcept { return x * that.y - that.x * y; }

    Vector2f min(const Vector2f& that) const noexcept {
        return Vector2f{std::min(x, that.x), std::min(y, that.y)};
    }

    Vector2f max(const Vector2f& that) const noexcept {
        return Vector2f{std::max(x, that.x), std::max(y, that.y)};
    }

    float length() const noexcept {
        return static_cast<float>(std::sqrt(static_cast<double>(x) * x + static_cast<double>(y) * y));
    }

    Vector2f normalize() const noexcept {
        const float len = length();
        return Vector2f{x / len, y / len};
    }

    Vector2f rotate(float angle) const noexcept {
        angle = std::fmod(angle, 360.0f);
        if (angle == 0.0f) {
            return *this;
        }
        if (angle == 90.0f) {
            return Vector2f{-y, x};
        }
        if (angle == 180.0f) {
            return Vector2f{-x, -y};
        }
        if (angle == 270.0f) {
            return Vector2f{y, -x};
        }

        const double radians = static_cast<double>(angle) * kDegToRad;
        const double r = std::hypot(static_cast<double>(x), static_cast<double>(y));
        const double theta = std::atan2(static_cast<double>(y), static_cast<double>(x));
        return Vector2f{
            static_cast<float>(r * std::cos(theta + radians)),
            static_cast<float>(r * std::sin(theta + radians))
        };
    }

    bool isNaN() const noexcept { return std::isnan(x) || std::isnan(y); }
    bool isInfinite() const noexcept { return std::isinf(x) || std::isinf(y); }
    bool isValid() const noexcept { return !isNaN() && !isInfinite(); }

    constexpr bool operator==(const Vector2f& that) const noexcept = default;
    constexpr bool operator!=(const Vector2f& that) const noexcept = default;
};

inline constexpr Vector2f Vector2f::kNull{0.0f, 0.0f};
inline constexpr Vector2f Vector2f::kMaxValue{std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
inline constexpr Vector2f Vector2f::kMinValue{-std::numeric_limits<float>::max(), -std::numeric_limits<float>::max()};

struct Vector3d {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    static const Vector3d kNull;
    static const Vector3d kMaxValue;
    static const Vector3d kMinValue;
    static const Vector3d kBaseVectorX;
    static const Vector3d kBaseVectorY;
    static const Vector3d kBaseVectorZ;

    constexpr Vector3d() noexcept = default;
    constexpr Vector3d(double xVal, double yVal, double zVal) noexcept : x(xVal), y(yVal), z(zVal) {}

    constexpr double operator[](int index) const noexcept {
        return index == 0 ? x : (index == 1 ? y : (index == 2 ? z : 0.0));
    }

    constexpr Vector3d with(int index, double val) const noexcept {
        if (index == 0) {
            return Vector3d{val, y, z};
        }
        if (index == 1) {
            return Vector3d{x, val, z};
        }
        if (index == 2) {
            return Vector3d{x, y, val};
        }
        return *this;
    }

    constexpr Vector3d withX(double val) const noexcept { return Vector3d{val, y, z}; }
    constexpr Vector3d withY(double val) const noexcept { return Vector3d{x, val, z}; }
    constexpr Vector3d withZ(double val) const noexcept { return Vector3d{x, y, val}; }

    constexpr double dot(const Vector3d& that) const noexcept {
        return x * that.x + y * that.y + z * that.z;
    }

    constexpr Vector3d cross(const Vector3d& that) const noexcept {
        return Vector3d{
            y * that.z - z * that.y,
            z * that.x - x * that.z,
            x * that.y - y * that.x
        };
    }

    double length() const noexcept {
        return std::sqrt(x * x + y * y + z * z);
    }

    Vector3d normalize() const noexcept {
        const double len = length();
        return Vector3d{x / len, y / len, z / len};
    }

    constexpr Vector3d operator-() const noexcept { return Vector3d{-x, -y, -z}; }

    constexpr Vector3d& operator+=(double v) noexcept {
        x += v;
        y += v;
        z += v;
        return *this;
    }

    constexpr Vector3d& operator+=(const Vector3d& that) noexcept {
        x += that.x;
        y += that.y;
        z += that.z;
        return *this;
    }

    constexpr Vector3d& operator-=(double v) noexcept {
        x -= v;
        y -= v;
        z -= v;
        return *this;
    }

    constexpr Vector3d& operator-=(const Vector3d& that) noexcept {
        x -= that.x;
        y -= that.y;
        z -= that.z;
        return *this;
    }

    constexpr Vector3d& operator*=(double s) noexcept {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }

    constexpr Vector3d& operator*=(const Vector3d& that) noexcept {
        x *= that.x;
        y *= that.y;
        z *= that.z;
        return *this;
    }

    friend constexpr Vector3d operator+(Vector3d lhs, double v) noexcept { return lhs += v; }
    friend constexpr Vector3d operator+(Vector3d lhs, const Vector3d& rhs) noexcept { return lhs += rhs; }
    friend constexpr Vector3d operator-(Vector3d lhs, double v) noexcept { return lhs -= v; }
    friend constexpr Vector3d operator-(Vector3d lhs, const Vector3d& rhs) noexcept { return lhs -= rhs; }
    friend constexpr Vector3d operator*(Vector3d lhs, double s) noexcept { return lhs *= s; }
    friend constexpr Vector3d operator*(double s, const Vector3d& rhs) noexcept { return rhs * s; }
    friend constexpr Vector3d operator*(Vector3d lhs, const Vector3d& rhs) noexcept { return lhs *= rhs; }

    Vector3d min(double v) const noexcept { return Vector3d{std::min(x, v), std::min(y, v), std::min(z, v)}; }
    Vector3d min(const Vector3d& that) const noexcept {
        return Vector3d{std::min(x, that.x), std::min(y, that.y), std::min(z, that.z)};
    }

    Vector3d max(double v) const noexcept { return Vector3d{std::max(x, v), std::max(y, v), std::max(z, v)}; }
    Vector3d max(const Vector3d& that) const noexcept {
        return Vector3d{std::max(x, that.x), std::max(y, that.y), std::max(z, that.z)};
    }

    /// Performs an extrinsic (X-Y-Z) rotation sequence in a right-handed coordinate system.
    /// angles (x, y, z) are rotation angles in degrees around the X, Y, Z axes.
    Vector3d rotate(const Vector3d& angles) const noexcept {
        if (angles.x == 0.0 && angles.y == 0.0 && angles.z == 0.0) {
            return *this;
        }

        const double phiX = angles.x * kDegToRad;
        const double phiY = angles.y * kDegToRad;
        const double phiZ = angles.z * kDegToRad;

        const double cx = std::cos(phiX);
        const double sx = std::sin(phiX);
        const double cy = std::cos(phiY);
        const double sy = std::sin(phiY);
        const double cz = std::cos(phiZ);
        const double sz = std::sin(phiZ);

        const double r00 = cz * cy;
        const double r01 = cz * sy * sx - sz * cx;
        const double r02 = cz * sy * cx + sz * sx;
        const double r10 = sz * cy;
        const double r11 = sz * sy * sx + cz * cx;
        const double r12 = sz * sy * cx - cz * sx;
        const double r20 = -sy;
        const double r21 = cy * sx;
        const double r22 = cy * cx;

        return Vector3d{
            r00 * x + r01 * y + r02 * z,
            r10 * x + r11 * y + r12 * z,
            r20 * x + r21 * y + r22 * z
        };
    }

    bool isNaN() const noexcept { return std::isnan(x) || std::isnan(y) || std::isnan(z); }
    bool isInfinite() const noexcept { return std::isinf(x) || std::isinf(y) || std::isinf(z); }
    bool isValid() const noexcept { return !isNaN() && !isInfinite(); }

    constexpr bool operator==(const Vector3d& that) const noexcept = default;
    constexpr bool operator!=(const Vector3d& that) const noexcept = default;
};

inline constexpr Vector3d Vector3d::kNull{0.0, 0.0, 0.0};
inline constexpr Vector3d Vector3d::kMaxValue{
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max()
};
inline constexpr Vector3d Vector3d::kMinValue{
    -std::numeric_limits<float>::max(),
    -std::numeric_limits<float>::max(),
    -std::numeric_limits<float>::max()
};
inline constexpr Vector3d Vector3d::kBaseVectorX{1.0, 0.0, 0.0};
inline constexpr Vector3d Vector3d::kBaseVectorY{0.0, 1.0, 0.0};
inline constexpr Vector3d Vector3d::kBaseVectorZ{0.0, 0.0, 1.0};

struct Vector3f {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    static const Vector3f kNull;
    static const Vector3f kMaxValue;
    static const Vector3f kMinValue;
    static const Vector3f kBaseVectorX;
    static const Vector3f kBaseVectorY;
    static const Vector3f kBaseVectorZ;

    constexpr Vector3f() noexcept = default;
    constexpr Vector3f(float xVal, float yVal, float zVal) noexcept : x(xVal), y(yVal), z(zVal) {}

    constexpr Vector3d toDouble() const noexcept {
        return Vector3d{static_cast<double>(x), static_cast<double>(y), static_cast<double>(z)};
    }

    static constexpr Vector3f fromDouble(const Vector3d& v) noexcept {
        return Vector3f{static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
    }

    constexpr float operator[](int index) const noexcept {
        return index == 0 ? x : (index == 1 ? y : (index == 2 ? z : 0.0f));
    }

    constexpr Vector3f with(int index, float val) const noexcept {
        if (index == 0) {
            return Vector3f{val, y, z};
        }
        if (index == 1) {
            return Vector3f{x, val, z};
        }
        if (index == 2) {
            return Vector3f{x, y, val};
        }
        return *this;
    }

    constexpr Vector3f withX(float val) const noexcept { return Vector3f{val, y, z}; }
    constexpr Vector3f withY(float val) const noexcept { return Vector3f{x, val, z}; }
    constexpr Vector3f withZ(float val) const noexcept { return Vector3f{x, y, val}; }

    constexpr float dot(const Vector3f& that) const noexcept {
        return x * that.x + y * that.y + z * that.z;
    }

    constexpr Vector3f cross(const Vector3f& that) const noexcept {
        return Vector3f{
            y * that.z - z * that.y,
            z * that.x - x * that.z,
            x * that.y - y * that.x
        };
    }

    float length() const noexcept {
        return static_cast<float>(std::sqrt(
            static_cast<double>(x) * x + static_cast<double>(y) * y + static_cast<double>(z) * z));
    }

    Vector3f normalize() const noexcept {
        const float len = length();
        return Vector3f{x / len, y / len, z / len};
    }

    constexpr Vector3f operator-() const noexcept { return Vector3f{-x, -y, -z}; }

    constexpr Vector3f& operator+=(float v) noexcept {
        x += v;
        y += v;
        z += v;
        return *this;
    }

    constexpr Vector3f& operator+=(const Vector3f& that) noexcept {
        x += that.x;
        y += that.y;
        z += that.z;
        return *this;
    }

    constexpr Vector3f& operator-=(float v) noexcept {
        x -= v;
        y -= v;
        z -= v;
        return *this;
    }

    constexpr Vector3f& operator-=(const Vector3f& that) noexcept {
        x -= that.x;
        y -= that.y;
        z -= that.z;
        return *this;
    }

    constexpr Vector3f& operator*=(float s) noexcept {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }

    constexpr Vector3f& operator*=(const Vector3f& that) noexcept {
        x *= that.x;
        y *= that.y;
        z *= that.z;
        return *this;
    }

    friend constexpr Vector3f operator+(Vector3f lhs, float v) noexcept { return lhs += v; }
    friend constexpr Vector3f operator+(Vector3f lhs, const Vector3f& rhs) noexcept { return lhs += rhs; }
    friend constexpr Vector3f operator-(Vector3f lhs, float v) noexcept { return lhs -= v; }
    friend constexpr Vector3f operator-(Vector3f lhs, const Vector3f& rhs) noexcept { return lhs -= rhs; }
    friend constexpr Vector3f operator*(Vector3f lhs, float s) noexcept { return lhs *= s; }
    friend constexpr Vector3f operator*(float s, const Vector3f& rhs) noexcept { return rhs * s; }
    friend constexpr Vector3f operator*(Vector3f lhs, const Vector3f& rhs) noexcept { return lhs *= rhs; }

    Vector3f min(float v) const noexcept { return Vector3f{std::min(x, v), std::min(y, v), std::min(z, v)}; }
    Vector3f min(const Vector3f& that) const noexcept {
        return Vector3f{std::min(x, that.x), std::min(y, that.y), std::min(z, that.z)};
    }

    Vector3f max(float v) const noexcept { return Vector3f{std::max(x, v), std::max(y, v), std::max(z, v)}; }
    Vector3f max(const Vector3f& that) const noexcept {
        return Vector3f{std::max(x, that.x), std::max(y, that.y), std::max(z, that.z)};
    }

    Vector3f rotate(const Vector3f& angles) const noexcept {
        if (angles.x == 0.0f && angles.y == 0.0f && angles.z == 0.0f) {
            return *this;
        }

        const double phiX = static_cast<double>(angles.x) * kDegToRad;
        const double phiY = static_cast<double>(angles.y) * kDegToRad;
        const double phiZ = static_cast<double>(angles.z) * kDegToRad;

        const double cx = std::cos(phiX);
        const double sx = std::sin(phiX);
        const double cy = std::cos(phiY);
        const double sy = std::sin(phiY);
        const double cz = std::cos(phiZ);
        const double sz = std::sin(phiZ);

        const double r00 = cz * cy;
        const double r01 = cz * sy * sx - sz * cx;
        const double r02 = cz * sy * cx + sz * sx;
        const double r10 = sz * cy;
        const double r11 = sz * sy * sx + cz * cx;
        const double r12 = sz * sy * cx - cz * sx;
        const double r20 = -sy;
        const double r21 = cy * sx;
        const double r22 = cy * cx;

        return Vector3f{
            static_cast<float>(r00 * x + r01 * y + r02 * z),
            static_cast<float>(r10 * x + r11 * y + r12 * z),
            static_cast<float>(r20 * x + r21 * y + r22 * z)
        };
    }

    constexpr Vector2f projectOnPlane(const Vector3f& origin, const Vector3f& axis1, const Vector3f& axis2) const noexcept {
        const Vector3f delta = *this - origin;
        return Vector2f{axis1.dot(delta), axis2.dot(delta)};
    }

    bool isNaN() const noexcept { return std::isnan(x) || std::isnan(y) || std::isnan(z); }
    bool isInfinite() const noexcept { return std::isinf(x) || std::isinf(y) || std::isinf(z); }
    bool isValid() const noexcept { return !isNaN() && !isInfinite(); }

    constexpr bool operator==(const Vector3f& that) const noexcept = default;
    constexpr bool operator!=(const Vector3f& that) const noexcept = default;
};

inline constexpr Vector3f Vector3f::kNull{0.0f, 0.0f, 0.0f};
inline constexpr Vector3f Vector3f::kMaxValue{
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max()
};
inline constexpr Vector3f Vector3f::kMinValue{
    -std::numeric_limits<float>::max(),
    -std::numeric_limits<float>::max(),
    -std::numeric_limits<float>::max()
};
inline constexpr Vector3f Vector3f::kBaseVectorX{1.0f, 0.0f, 0.0f};
inline constexpr Vector3f Vector3f::kBaseVectorY{0.0f, 1.0f, 0.0f};
inline constexpr Vector3f Vector3f::kBaseVectorZ{0.0f, 0.0f, 1.0f};

struct Vector4f {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;

    static const Vector4f kNull;
    static const Vector4f kMaxValue;
    static const Vector4f kMinValue;

    constexpr Vector4f() noexcept = default;
    constexpr Vector4f(float xVal, float yVal, float zVal, float wVal) noexcept
        : x(xVal), y(yVal), z(zVal), w(wVal) {}

    constexpr float operator[](int index) const noexcept {
        switch (index) {
        case 0: return x;
        case 1: return y;
        case 2: return z;
        case 3: return w;
        default: return 0.0f;
        }
    }

    constexpr Vector4f withX(float val) const noexcept { return Vector4f{val, y, z, w}; }
    constexpr Vector4f withY(float val) const noexcept { return Vector4f{x, val, z, w}; }
    constexpr Vector4f withZ(float val) const noexcept { return Vector4f{x, y, val, w}; }
    constexpr Vector4f withW(float val) const noexcept { return Vector4f{x, y, z, val}; }

    bool isNaN() const noexcept { return std::isnan(x) || std::isnan(y) || std::isnan(z) || std::isnan(w); }
    bool isInfinite() const noexcept { return std::isinf(x) || std::isinf(y) || std::isinf(z) || std::isinf(w); }
    bool isValid() const noexcept { return !isNaN() && !isInfinite(); }

    constexpr bool operator==(const Vector4f& that) const noexcept = default;
    constexpr bool operator!=(const Vector4f& that) const noexcept = default;
};

inline constexpr Vector4f Vector4f::kNull{0.0f, 0.0f, 0.0f, 0.0f};
inline constexpr Vector4f Vector4f::kMaxValue{
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max()
};
inline constexpr Vector4f Vector4f::kMinValue{
    -std::numeric_limits<float>::max(),
    -std::numeric_limits<float>::max(),
    -std::numeric_limits<float>::max(),
    -std::numeric_limits<float>::max()
};

struct AABB {
    Vector3d min = Vector3d::kMaxValue;
    Vector3d max = Vector3d::kMinValue;

    static const AABB kZero;

    constexpr AABB() noexcept = default;
    constexpr AABB(const Vector3d& mins, const Vector3d& maxs) noexcept : min(mins), max(maxs) {}

    constexpr Vector3d size() const noexcept { return max - min; }

    AABB include(const AABB& that) const noexcept {
        return AABB{min.min(that.min), max.max(that.max)};
    }

    constexpr AABB expand(double e) const noexcept {
        return expand(Vector3d{e, e, e});
    }

    constexpr AABB expand(const Vector3d& v) const noexcept {
        return AABB{min - v, max + v};
    }

    constexpr bool intersectsWith(const AABB& that) const noexcept {
        return that.max.x > min.x && that.min.x < max.x
            && that.max.y > min.y && that.min.y < max.y
            && that.max.z > min.z && that.min.z < max.z;
    }

    constexpr bool operator==(const AABB& that) const noexcept = default;
    constexpr bool operator!=(const AABB& that) const noexcept = default;
};

inline constexpr AABB AABB::kZero{Vector3d::kMaxValue, Vector3d::kMinValue};

struct AlphanumComparator {
    static int compare(QStringView s1, QStringView s2) noexcept {
        auto isAsciiDigit = [](QChar ch) noexcept {
            return ch >= u'0' && ch <= u'9';
        };

        auto nextChunk = [&](QStringView s, qsizetype& pos) noexcept -> QStringView {
            if (pos >= s.size()) {
                return {};
            }
            const qsizetype start = pos;
            const bool digitChunk = isAsciiDigit(s[pos]);
            ++pos;
            while (pos < s.size() && isAsciiDigit(s[pos]) == digitChunk) {
                ++pos;
            }
            return s.sliced(start, pos - start);
        };

        auto compareNumbers = [](QStringView n1, QStringView n2) noexcept -> int {
            qsizetype z1 = 0;
            while (z1 < n1.size() && n1[z1] == u'0') {
                ++z1;
            }
            qsizetype z2 = 0;
            while (z2 < n2.size() && n2[z2] == u'0') {
                ++z2;
            }

            if (z2 != z1) {
                return static_cast<int>(z2 - z1);
            }

            const QStringView trim1 = n1.sliced(z1);
            const QStringView trim2 = n2.sliced(z2);
            const bool leadingZero = (z1 + z2) > 0;

            if (!leadingZero && trim1.size() != trim2.size()) {
                return static_cast<int>(trim1.size() - trim2.size());
            }

            const qsizetype minLen = std::min(trim1.size(), trim2.size());
            for (qsizetype i = 0; i < minLen; ++i) {
                const int d1 = trim1[i].unicode() - u'0';
                const int d2 = trim2[i].unicode() - u'0';
                if (d1 != d2) {
                    return d1 - d2;
                }
            }
            return 0;
        };

        qsizetype p1 = 0;
        qsizetype p2 = 0;
        while (p1 < s1.size() && p2 < s2.size()) {
            const QStringView c1 = nextChunk(s1, p1);
            const QStringView c2 = nextChunk(s2, p2);

            int result = 0;
            if (isAsciiDigit(c1[0]) && isAsciiDigit(c2[0])) {
                result = compareNumbers(c1, c2);
            } else {
                result = c1.compare(c2);
            }

            if (result != 0) {
                return result;
            }
        }

        const bool has1 = p1 < s1.size();
        const bool has2 = p2 < s2.size();
        return (has1 ? 1 : 0) - (has2 ? 1 : 0);
    }

    bool operator()(const QString& a, const QString& b) const noexcept {
        return compare(a, b) < 0;
    }
};

class BinarySpanReader : public Core::Binary::BinarySpanReader {
public:
    using Core::Binary::BinarySpanReader::BinarySpanReader;

    Vector3f readVector3f() noexcept {
        if (!ensureAvailable(12)) {
            return {};
        }
        const float x = readFloat();
        const float y = readFloat();
        const float z = readFloat();
        return Vector3f{x, y, z};
    }

    Vector3f readVector3iAsFloat() noexcept {
        if (!ensureAvailable(12)) {
            return {};
        }
        const std::int32_t x = readInt32();
        const std::int32_t y = readInt32();
        const std::int32_t z = readInt32();
        return Vector3f{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
    }

    Vector4f readVector4f() noexcept {
        if (!ensureAvailable(16)) {
            return {};
        }
        const float x = readFloat();
        const float y = readFloat();
        const float z = readFloat();
        const float w = readFloat();
        return Vector4f{x, y, z, w};
    }
};

} // namespace Domain::Bsp::Internal
