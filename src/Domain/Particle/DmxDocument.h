#pragma once

#include <QByteArray>
#include <QString>
#include <QStringView>
#include <QVector>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <variant>

namespace Domain::Particle {

/**
 * @brief Base scalar attribute types defined by Valve DMX binary formats (v1-v5).
 *
 * Array attributes are encoded in DMX as (scalarType + 14) in the range 15..28
 * and represented on DmxAttribute via the base type plus isArray == true.
 */
enum class DmxAttributeType : int {
    Unknown = 0,
    Element = 1,
    Int = 2,
    Float = 3,
    Bool = 4,
    String = 5,
    Binary = 6,
    Time = 7,
    Color = 8,
    Vec2 = 9,
    Vec3 = 10,
    Vec4 = 11,
    QAngle = 12,
    Quaternion = 13,
    Matrix = 14,
};

struct DmxColor {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;

    bool operator==(const DmxColor& other) const noexcept = default;
};

struct DmxVec2 {
    float x = 0.0f;
    float y = 0.0f;

    bool operator==(const DmxVec2& other) const noexcept = default;
};

struct DmxVec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    bool operator==(const DmxVec3& other) const noexcept = default;
};

struct DmxVec4 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;

    bool operator==(const DmxVec4& other) const noexcept = default;
};

struct DmxMatrix {
    std::array<float, 16> m = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };

    bool operator==(const DmxMatrix& other) const noexcept = default;
};

/**
 * @brief Reference to another element inside a DMX document or an external stub GUID.
 *
 * index >= 0 : valid index into DmxDocument::elements
 * index == -1: null reference
 * index == -2: external stub reference carrying stubGuid
 */
struct DmxElementRef {
    std::int32_t index = -1;
    QString stubGuid;

    bool isNull() const noexcept { return index == -1; }
    bool isStub() const noexcept { return index == -2; }
    bool isValidIndex() const noexcept { return index >= 0; }

    bool operator==(const DmxElementRef& other) const = default;
};

using DmxValue = std::variant<
    std::monostate,
    DmxElementRef,
    std::int32_t,
    float,
    bool,
    QString,
    QByteArray,
    double,
    DmxColor,
    DmxVec2,
    DmxVec3,
    DmxVec4,
    DmxMatrix,
    QVector<DmxElementRef>,
    QVector<std::int32_t>,
    QVector<float>,
    QVector<bool>,
    QVector<QString>,
    QVector<QByteArray>,
    QVector<double>,
    QVector<DmxColor>,
    QVector<DmxVec2>,
    QVector<DmxVec3>,
    QVector<DmxVec4>,
    QVector<DmxMatrix>>;

struct DmxAttribute {
    QString name;
    DmxAttributeType type = DmxAttributeType::Unknown;
    bool isArray = false;
    DmxValue value;

    std::optional<std::int32_t> asInt() const noexcept
    {
        if (const auto* v = std::get_if<std::int32_t>(&value)) {
            return *v;
        }
        if (const auto* b = std::get_if<bool>(&value)) {
            return *b ? 1 : 0;
        }
        return std::nullopt;
    }

    std::optional<float> asFloat() const noexcept
    {
        if (const auto* v = std::get_if<float>(&value)) {
            return *v;
        }
        if (const auto* d = std::get_if<double>(&value)) {
            return static_cast<float>(*d);
        }
        if (const auto* i = std::get_if<std::int32_t>(&value)) {
            return static_cast<float>(*i);
        }
        return std::nullopt;
    }

    std::optional<double> asDouble() const noexcept
    {
        if (const auto* d = std::get_if<double>(&value)) {
            return *d;
        }
        if (const auto* f = std::get_if<float>(&value)) {
            return static_cast<double>(*f);
        }
        if (const auto* i = std::get_if<std::int32_t>(&value)) {
            return static_cast<double>(*i);
        }
        return std::nullopt;
    }

    std::optional<bool> asBool() const noexcept
    {
        if (const auto* b = std::get_if<bool>(&value)) {
            return *b;
        }
        if (const auto* i = std::get_if<std::int32_t>(&value)) {
            return *i != 0;
        }
        return std::nullopt;
    }

    std::optional<QString> asString() const
    {
        if (const auto* s = std::get_if<QString>(&value)) {
            return *s;
        }
        return std::nullopt;
    }

    const QByteArray* asBinary() const noexcept
    {
        return std::get_if<QByteArray>(&value);
    }

    std::optional<DmxColor> asColor() const noexcept
    {
        if (const auto* c = std::get_if<DmxColor>(&value)) {
            return *c;
        }
        return std::nullopt;
    }

    std::optional<DmxVec2> asVec2() const noexcept
    {
        if (const auto* v = std::get_if<DmxVec2>(&value)) {
            return *v;
        }
        return std::nullopt;
    }

    std::optional<DmxVec3> asVec3() const noexcept
    {
        if (const auto* v = std::get_if<DmxVec3>(&value)) {
            return *v;
        }
        return std::nullopt;
    }

    std::optional<DmxVec4> asVec4() const noexcept
    {
        if (const auto* v = std::get_if<DmxVec4>(&value)) {
            return *v;
        }
        return std::nullopt;
    }

    const DmxMatrix* asMatrix() const noexcept
    {
        return std::get_if<DmxMatrix>(&value);
    }

    std::optional<DmxElementRef> asElementRef() const noexcept
    {
        if (const auto* r = std::get_if<DmxElementRef>(&value)) {
            return *r;
        }
        return std::nullopt;
    }

    const QVector<DmxElementRef>* asElementArray() const noexcept
    {
        return std::get_if<QVector<DmxElementRef>>(&value);
    }

    const QVector<std::int32_t>* asIntArray() const noexcept
    {
        return std::get_if<QVector<std::int32_t>>(&value);
    }

    const QVector<float>* asFloatArray() const noexcept
    {
        return std::get_if<QVector<float>>(&value);
    }

    const QVector<bool>* asBoolArray() const noexcept
    {
        return std::get_if<QVector<bool>>(&value);
    }

    const QVector<QString>* asStringArray() const noexcept
    {
        return std::get_if<QVector<QString>>(&value);
    }

    const QVector<QByteArray>* asBinaryArray() const noexcept
    {
        return std::get_if<QVector<QByteArray>>(&value);
    }

    const QVector<double>* asTimeArray() const noexcept
    {
        return std::get_if<QVector<double>>(&value);
    }

    const QVector<DmxColor>* asColorArray() const noexcept
    {
        return std::get_if<QVector<DmxColor>>(&value);
    }

    const QVector<DmxVec2>* asVec2Array() const noexcept
    {
        return std::get_if<QVector<DmxVec2>>(&value);
    }

    const QVector<DmxVec3>* asVec3Array() const noexcept
    {
        return std::get_if<QVector<DmxVec3>>(&value);
    }

    const QVector<DmxVec4>* asVec4Array() const noexcept
    {
        return std::get_if<QVector<DmxVec4>>(&value);
    }

    const QVector<DmxMatrix>* asMatrixArray() const noexcept
    {
        return std::get_if<QVector<DmxMatrix>>(&value);
    }
};

struct DmxElement {
    QString type;
    QString name;
    std::array<std::byte, 16> guid{};
    QVector<DmxAttribute> attributes;

    const DmxAttribute* findAttribute(QStringView attrName) const
    {
        for (const auto& attr : attributes) {
            if (attr.name.compare(attrName, Qt::CaseInsensitive) == 0) {
                return &attr;
            }
        }
        return nullptr;
    }
};

struct DmxDocument {
    int encodingVersion = 0;
    QString formatName;
    int formatVersion = 0;
    QVector<DmxElement> elements;

    const DmxElement* elementAt(std::int32_t index) const noexcept
    {
        if (index < 0 || index >= static_cast<std::int32_t>(elements.size())) {
            return nullptr;
        }
        return &elements[index];
    }

    const DmxElement* rootElement() const noexcept
    {
        return elements.isEmpty() ? nullptr : &elements.first();
    }
};

} // namespace Domain::Particle
