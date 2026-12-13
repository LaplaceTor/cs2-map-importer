#pragma once

#include <QLatin1StringView>
#include <QString>
#include <QStringView>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <variant>
#include <vector>

namespace Domain::Particle {

/**
 * @brief Typed KV3 resource path string serialized as resource:"<path>".
 */
struct Kv3ResourceString {
    QString path;

    bool operator==(const Kv3ResourceString& other) const = default;
};

struct Kv3Value;
struct Kv3ObjectEntry;

/**
 * @brief Ordered KV3 array node.
 */
struct Kv3Array {
    std::vector<Kv3Value> items;

    Kv3Array();
    Kv3Array(const Kv3Array& other);
    Kv3Array(Kv3Array&& other) noexcept;
    Kv3Array& operator=(const Kv3Array& other);
    Kv3Array& operator=(Kv3Array&& other) noexcept;
    ~Kv3Array();

    bool isEmpty() const noexcept;
    std::size_t size() const noexcept;
    void reserve(std::size_t count);
    void append(Kv3Value value);

    static Kv3Array fromVec3(double x, double y, double z);
    static Kv3Array fromColor3(std::uint8_t r, std::uint8_t g, std::uint8_t b);
    static Kv3Array fromColor4(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a);
};

/**
 * @brief Insertion-order-preserving KV3 object node.
 */
struct Kv3Object {
    std::vector<Kv3ObjectEntry> entries;

    Kv3Object();
    Kv3Object(const Kv3Object& other);
    Kv3Object(Kv3Object&& other) noexcept;
    Kv3Object& operator=(const Kv3Object& other);
    Kv3Object& operator=(Kv3Object&& other) noexcept;
    ~Kv3Object();

    bool isEmpty() const noexcept;
    std::size_t size() const noexcept;
    void reserve(std::size_t count);

    /**
     * @brief Sets key to value, updating an existing entry in-place or appending if absent.
     */
    void set(QString key, Kv3Value value);

    /**
     * @brief Appends a new key-value pair without checking for existing keys.
     */
    void append(QString key, Kv3Value value);

    bool contains(QStringView key) const;
    const Kv3Value* find(QStringView key) const;
    Kv3Value* find(QStringView key);
    bool remove(QStringView key);
};

/**
 * @brief Variant value node for CS2 KV3 text serialization.
 */
struct Kv3Value {
    using Storage = std::variant<
        std::monostate,
        bool,
        std::int64_t,
        double,
        QString,
        Kv3ResourceString,
        Kv3Array,
        Kv3Object>;

    Storage storage;

    Kv3Value() = default;
    Kv3Value(std::nullptr_t) noexcept : storage(std::monostate{}) {}
    Kv3Value(bool v) noexcept : storage(v) {}
    Kv3Value(int v) noexcept : storage(static_cast<std::int64_t>(v)) {}
    Kv3Value(std::int64_t v) noexcept : storage(v) {}
    Kv3Value(float v) noexcept : storage(static_cast<double>(v)) {}
    Kv3Value(double v) noexcept : storage(v) {}
    Kv3Value(QString v) : storage(std::move(v)) {}
    Kv3Value(const char* v) : storage(QString::fromUtf8(v ? v : "")) {}
    Kv3Value(QLatin1StringView v) : storage(QString(v)) {}
    Kv3Value(Kv3ResourceString v) : storage(std::move(v)) {}
    Kv3Value(Kv3Array v) : storage(std::move(v)) {}
    Kv3Value(Kv3Object v) : storage(std::move(v)) {}

    static Kv3Value resource(QString path)
    {
        return Kv3Value(Kv3ResourceString{std::move(path)});
    }

    bool isNull() const noexcept { return std::holds_alternative<std::monostate>(storage); }
    bool isBool() const noexcept { return std::holds_alternative<bool>(storage); }
    bool isInt() const noexcept { return std::holds_alternative<std::int64_t>(storage); }
    bool isDouble() const noexcept { return std::holds_alternative<double>(storage); }
    bool isString() const noexcept { return std::holds_alternative<QString>(storage); }
    bool isResource() const noexcept { return std::holds_alternative<Kv3ResourceString>(storage); }
    bool isArray() const noexcept { return std::holds_alternative<Kv3Array>(storage); }
    bool isObject() const noexcept { return std::holds_alternative<Kv3Object>(storage); }
};

struct Kv3ObjectEntry {
    QString key;
    Kv3Value value;
};

// Out-of-line inline definitions after Kv3Value and Kv3ObjectEntry are complete.

inline Kv3Array::Kv3Array() = default;
inline Kv3Array::Kv3Array(const Kv3Array& other) = default;
inline Kv3Array::Kv3Array(Kv3Array&& other) noexcept = default;
inline Kv3Array& Kv3Array::operator=(const Kv3Array& other) = default;
inline Kv3Array& Kv3Array::operator=(Kv3Array&& other) noexcept = default;
inline Kv3Array::~Kv3Array() = default;

inline bool Kv3Array::isEmpty() const noexcept { return items.empty(); }
inline std::size_t Kv3Array::size() const noexcept { return items.size(); }
inline void Kv3Array::reserve(std::size_t count) { items.reserve(count); }
inline void Kv3Array::append(Kv3Value value) { items.push_back(std::move(value)); }

inline Kv3Array Kv3Array::fromVec3(double x, double y, double z)
{
    Kv3Array arr;
    arr.reserve(3);
    arr.append(x);
    arr.append(y);
    arr.append(z);
    return arr;
}

inline Kv3Array Kv3Array::fromColor3(std::uint8_t r, std::uint8_t g, std::uint8_t b)
{
    Kv3Array arr;
    arr.reserve(3);
    arr.append(static_cast<std::int64_t>(r));
    arr.append(static_cast<std::int64_t>(g));
    arr.append(static_cast<std::int64_t>(b));
    return arr;
}

inline Kv3Array Kv3Array::fromColor4(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a)
{
    Kv3Array arr;
    arr.reserve(4);
    arr.append(static_cast<std::int64_t>(r));
    arr.append(static_cast<std::int64_t>(g));
    arr.append(static_cast<std::int64_t>(b));
    arr.append(static_cast<std::int64_t>(a));
    return arr;
}

inline Kv3Object::Kv3Object() = default;
inline Kv3Object::Kv3Object(const Kv3Object& other) = default;
inline Kv3Object::Kv3Object(Kv3Object&& other) noexcept = default;
inline Kv3Object& Kv3Object::operator=(const Kv3Object& other) = default;
inline Kv3Object& Kv3Object::operator=(Kv3Object&& other) noexcept = default;
inline Kv3Object::~Kv3Object() = default;

inline bool Kv3Object::isEmpty() const noexcept { return entries.empty(); }
inline std::size_t Kv3Object::size() const noexcept { return entries.size(); }
inline void Kv3Object::reserve(std::size_t count) { entries.reserve(count); }

inline void Kv3Object::set(QString key, Kv3Value value)
{
    for (auto& entry : entries) {
        if (entry.key == key) {
            entry.value = std::move(value);
            return;
        }
    }
    entries.push_back(Kv3ObjectEntry{std::move(key), std::move(value)});
}

inline void Kv3Object::append(QString key, Kv3Value value)
{
    entries.push_back(Kv3ObjectEntry{std::move(key), std::move(value)});
}

inline bool Kv3Object::contains(QStringView key) const
{
    return find(key) != nullptr;
}

inline const Kv3Value* Kv3Object::find(QStringView key) const
{
    for (const auto& entry : entries) {
        if (entry.key == key) {
            return &entry.value;
        }
    }
    return nullptr;
}

inline Kv3Value* Kv3Object::find(QStringView key)
{
    for (auto& entry : entries) {
        if (entry.key == key) {
            return &entry.value;
        }
    }
    return nullptr;
}

inline bool Kv3Object::remove(QStringView key)
{
    const auto it = std::remove_if(entries.begin(), entries.end(), [key](const Kv3ObjectEntry& entry) {
        return entry.key == key;
    });
    if (it == entries.end()) {
        return false;
    }
    entries.erase(it, entries.end());
    return true;
}

} // namespace Domain::Particle
