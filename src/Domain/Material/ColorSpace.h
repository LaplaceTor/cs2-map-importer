#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace Domain::Material {

/**
 * @brief Shared 2D UV affine transform matching Source 1 VMT texture transforms
 *        (center, scale, rotate in degrees, translate).
 */
struct UvTransform2D {
    std::array<float, 2> center = {0.5f, 0.5f};
    std::array<float, 2> scale = {1.0f, 1.0f};
    float rotateDeg = 0.0f;
    std::array<float, 2> translate = {0.0f, 0.0f};

    [[nodiscard]] bool isIdentity() const noexcept
    {
        constexpr float kEps = 1e-5f;
        return std::abs(scale[0] - 1.0f) <= kEps
            && std::abs(scale[1] - 1.0f) <= kEps
            && std::abs(rotateDeg) <= kEps
            && std::abs(translate[0]) <= kEps
            && std::abs(translate[1]) <= kEps;
    }
};

namespace ColorSpace {

/**
 * @brief IEC 61966-2-1 sRGB EOTF (decode): 8-bit sRGB value -> linear float [0, 1].
 */
inline float srgbDecodeByte(unsigned char encoded) noexcept
{
    static const std::array<float, 256> kLut = [] {
        std::array<float, 256> table{};
        for (std::size_t i = 0; i < table.size(); ++i) {
            const float c = static_cast<float>(i) / 255.0f;
            table[i] = c <= 0.04045f
                ? (c / 12.92f)
                : std::pow((c + 0.055f) / 1.055f, 2.4f);
        }
        return table;
    }();
    return kLut[encoded];
}

/**
 * @brief IEC 61966-2-1 sRGB EOTF (decode): normalized float sRGB -> linear float [0, 1].
 */
inline float srgbToLinear(float c) noexcept
{
    const float clamped = std::isfinite(c) ? std::clamp(c, 0.0f, 1.0f) : 0.0f;
    return clamped <= 0.04045f
        ? (clamped / 12.92f)
        : std::pow((clamped + 0.055f) / 1.055f, 2.4f);
}

/**
 * @brief IEC 61966-2-1 sRGB OETF (encode): linear float -> normalized sRGB float [0, 1].
 */
inline float linearToSrgb(float c) noexcept
{
    const float clamped = std::isfinite(c) ? std::clamp(c, 0.0f, 1.0f) : 0.0f;
    return clamped <= 0.0031308f
        ? (clamped * 12.92f)
        : (1.055f * std::pow(clamped, 1.0f / 2.4f) - 0.055f);
}

/**
 * @brief IEC 61966-2-1 sRGB OETF (encode): linear float -> 8-bit sRGB byte.
 */
inline unsigned char srgbEncodeFloat(float linear) noexcept
{
    return static_cast<unsigned char>(std::lround(linearToSrgb(linear) * 255.0f));
}

/**
 * @brief Quantizes a linear float in [0, 1] directly to an 8-bit byte without gamma encoding.
 */
inline unsigned char quantizeLinear(float value) noexcept
{
    const float clamped = std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f;
    return static_cast<unsigned char>(std::lround(clamped * 255.0f));
}

} // namespace ColorSpace

} // namespace Domain::Material
