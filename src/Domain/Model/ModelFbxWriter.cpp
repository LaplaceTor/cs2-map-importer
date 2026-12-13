#include "Domain/Model/ModelFbxWriter.h"

#include <QCoreApplication>
#include <QHash>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <QtZlib/zlib.h>
#ifdef crc32
#undef crc32
#endif

#include "Core/Error/Error.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/AtomicFile.h"

namespace Domain::Model {
namespace {

constexpr std::uint32_t kFbxVersion = 7400U;
constexpr std::int64_t kFbxKTimeOneSecond = 46186158000LL;
constexpr std::size_t kCompressThreshold = 64;
constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;

// Verified Binary FBX 7.4 header/footer triplet (1970-01-01 10:00:00:000)
constexpr std::array<std::uint8_t, 16> kFbxFileId = {
    0x28, 0xb3, 0x2a, 0xeb, 0xb6, 0x24, 0xcc, 0xc2,
    0xbf, 0xc8, 0xb0, 0x2a, 0xa9, 0x2b, 0xfc, 0xf1
};
constexpr const char* kFbxCreationTime = "1970-01-01 10:00:00:000";
constexpr const char* kFbxCreator = "CS2MapImporter PureFBX74";
constexpr std::array<std::uint8_t, 16> kFbxFooterId = {
    0xfa, 0xbc, 0xab, 0x09, 0xd0, 0xc8, 0xd4, 0x66,
    0xb1, 0x76, 0xfb, 0x83, 0x1c, 0xf7, 0x26, 0x7e
};
constexpr std::array<std::uint8_t, 16> kFbxFooterMagic = {
    0xf8, 0x5a, 0x8c, 0x6a, 0xde, 0xf5, 0xd9, 0x7e,
    0xec, 0xe9, 0x0c, 0xe3, 0x75, 0x8f, 0x29, 0x0b
};

// ============================================================================
// Math Helpers (Source 1 / FBX Quaternion <-> Matrix <-> Euler XYZ Degrees)
// ============================================================================

using Mat3 = std::array<std::array<double, 3>, 3>;
using Mat4 = std::array<std::array<double, 4>, 4>;

Mat3 quatToMat3(const std::array<float, 4>& q) {
    const double x = static_cast<double>(q[0]);
    const double y = static_cast<double>(q[1]);
    const double z = static_cast<double>(q[2]);
    const double w = static_cast<double>(q[3]);

    const double xx = x * x;
    const double yy = y * y;
    const double zz = z * z;
    const double xy = x * y;
    const double xz = x * z;
    const double yz = y * z;
    const double wx = w * x;
    const double wy = w * y;
    const double wz = w * z;

    return {{
        {1.0 - 2.0 * (yy + zz), 2.0 * (xy - wz),       2.0 * (xz + wy)},
        {2.0 * (xy + wz),       1.0 - 2.0 * (xx + zz), 2.0 * (yz - wx)},
        {2.0 * (xz - wy),       2.0 * (yz + wx),       1.0 - 2.0 * (xx + yy)},
    }};
}

std::array<double, 3> mat3ToEulerXyzDeg(const Mat3& m) {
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
    return {rx * kRadToDeg, ry * kRadToDeg, rz * kRadToDeg};
}

std::array<double, 3> quatToEulerXyzDeg(const std::array<float, 4>& q) {
    return mat3ToEulerXyzDeg(quatToMat3(q));
}

Mat4 mat4FromPosQuat(const std::array<float, 3>& pos, const std::array<float, 4>& q) {
    const Mat3 m = quatToMat3(q);
    return {{
        {m[0][0], m[0][1], m[0][2], static_cast<double>(pos[0])},
        {m[1][0], m[1][1], m[1][2], static_cast<double>(pos[1])},
        {m[2][0], m[2][1], m[2][2], static_cast<double>(pos[2])},
        {0.0,     0.0,     0.0,     1.0},
    }};
}

Mat4 mat4Identity() {
    return {{
        {1.0, 0.0, 0.0, 0.0},
        {0.0, 1.0, 0.0, 0.0},
        {0.0, 0.0, 1.0, 0.0},
        {0.0, 0.0, 0.0, 1.0},
    }};
}

Mat4 mat4Mul(const Mat4& a, const Mat4& b) {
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

std::vector<double> mat4ToFbxColMajor(const Mat4& m) {
    return {
        m[0][0], m[1][0], m[2][0], m[3][0],
        m[0][1], m[1][1], m[2][1], m[3][1],
        m[0][2], m[1][2], m[2][2], m[3][2],
        m[0][3], m[1][3], m[2][3], m[3][3],
    };
}

std::vector<Mat4> computeBoneWorldMatrices(const QVector<ModelBone>& bones) {
    const int n = static_cast<int>(bones.size());
    std::vector<Mat4> world(static_cast<std::size_t>(n), mat4Identity());
    std::vector<std::uint8_t> state(static_cast<std::size_t>(n), 0); // 0=unvisited, 1=visiting, 2=done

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
            // Cycle guard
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

std::array<double, 3> unwrapEulerDeg(const std::array<double, 3>& prevDeg, const std::array<double, 3>& curDeg) {
    std::array<double, 3> out = curDeg;
    for (std::size_t i = 0; i < 3; ++i) {
        while (out[i] - prevDeg[i] > 180.0) {
            out[i] -= 360.0;
        }
        while (out[i] - prevDeg[i] < -180.0) {
            out[i] += 360.0;
        }
    }
    return out;
}

// ============================================================================
// Binary FBX 7.4 Tree & Serializer
// ============================================================================

struct FbxRawBytes {
    std::vector<std::uint8_t> data;
};

struct FbxProp {
    char type = 'I';
    std::variant<
        std::int16_t,
        std::uint8_t,
        std::int32_t,
        float,
        double,
        std::int64_t,
        std::string,
        FbxRawBytes,
        std::vector<double>,
        std::vector<float>,
        std::vector<std::int32_t>,
        std::vector<std::int64_t>,
        std::vector<std::uint8_t>> value;

    static FbxProp i16(std::int16_t v) { return FbxProp{'Y', v}; }
    static FbxProp u8(std::uint8_t v) { return FbxProp{'C', v}; }
    static FbxProp i32(std::int32_t v) { return FbxProp{'I', v}; }
    static FbxProp f32(float v) { return FbxProp{'F', v}; }
    static FbxProp f64(double v) { return FbxProp{'D', v}; }
    static FbxProp i64(std::int64_t v) { return FbxProp{'L', v}; }
    static FbxProp str(std::string v) { return FbxProp{'S', std::move(v)}; }
    static FbxProp raw(std::vector<std::uint8_t> v) { return FbxProp{'R', FbxRawBytes{std::move(v)}}; }
    static FbxProp arrD(std::vector<double> v) { return FbxProp{'d', std::move(v)}; }
    static FbxProp arrF(std::vector<float> v) { return FbxProp{'f', std::move(v)}; }
    static FbxProp arrI(std::vector<std::int32_t> v) { return FbxProp{'i', std::move(v)}; }
    static FbxProp arrL(std::vector<std::int64_t> v) { return FbxProp{'l', std::move(v)}; }
    static FbxProp arrB(std::vector<std::uint8_t> v) { return FbxProp{'b', std::move(v)}; }
};

struct FbxNode {
    std::string name;
    std::vector<FbxProp> props;
    std::vector<FbxNode> children;
    bool isBlock = false; // If true and props.empty(), emits 13-byte null sentinel even when children.empty()
};

std::string fbxObjName(const QString& name, const char* cls) {
    const QByteArray utf8 = name.toUtf8();
    std::string out;
    out.reserve(static_cast<std::size_t>(utf8.size()) + 2 + std::strlen(cls));
    out.append(utf8.constData(), static_cast<std::size_t>(utf8.size()));
    out.push_back('\0');
    out.push_back('\x01');
    out.append(cls);
    return out;
}

FbxNode makeP(
    const char* propName,
    const char* type1,
    const char* type2,
    const char* flags,
    std::initializer_list<FbxProp> values = {})
{
    FbxNode n;
    n.name = "P";
    n.props.reserve(4 + values.size());
    n.props.push_back(FbxProp::str(propName));
    n.props.push_back(FbxProp::str(type1));
    n.props.push_back(FbxProp::str(type2));
    n.props.push_back(FbxProp::str(flags));
    for (const auto& v : values) {
        n.props.push_back(v);
    }
    return n;
}

FbxNode makeLeaf(const char* name, std::initializer_list<FbxProp> props) {
    FbxNode n;
    n.name = name;
    n.props.assign(props.begin(), props.end());
    return n;
}

FbxNode makeBlock(
    const char* name,
    std::initializer_list<FbxProp> props,
    std::vector<FbxNode> children = {})
{
    FbxNode n;
    n.name = name;
    n.props.assign(props.begin(), props.end());
    n.children = std::move(children);
    n.isBlock = true;
    return n;
}

class FbxBinSerializer {
public:
    Core::Result<QByteArray> build(const std::vector<FbxNode>& rootNodes) {
        m_buf.clear();
        m_buf.reserve(65536);

        // 27-byte FBX 7.4 binary header
        static constexpr char kMagic[23] = {
            'K','a','y','d','a','r','a',' ','F','B','X',' ','B','i','n','a','r','y',' ',' ','\0','\x1a','\0'
        };
        appendRaw(kMagic, sizeof(kMagic));
        appendU32(kFbxVersion);

        for (const auto& node : rootNodes) {
            if (!writeNode(node)) {
                return Core::Result<QByteArray>::failure(
                    Core::Error::Error(
                        Core::Error::ErrorCode::CorruptedData,
                        QCoreApplication::translate("ModelFbxWriter", "Binary FBX 7.4 size exceeded 32-bit offset limit"),
                        QStringLiteral("Node '%1' exceeded 4 GiB binary FBX 7.4 offset limit").arg(QString::fromStdString(node.name))));
            }
        }

        // Root 13-byte null sentinel
        appendZeros(13);

        // Verified FBX 7.4 footer with 16-byte alignment padding
        appendRaw(kFbxFooterId.data(), kFbxFooterId.size());
        std::size_t pad = (16 - (m_buf.size() % 16)) % 16;
        if (pad == 0) {
            pad = 16;
        }
        appendZeros(pad);
        appendZeros(4);
        appendU32(kFbxVersion);
        appendZeros(120);
        appendRaw(kFbxFooterMagic.data(), kFbxFooterMagic.size());

        if (m_buf.size() > static_cast<std::size_t>(std::numeric_limits<qsizetype>::max())) {
            return Core::Result<QByteArray>::failure(
                Core::Error::Error(
                    Core::Error::ErrorCode::CorruptedData,
                    QCoreApplication::translate("ModelFbxWriter", "Binary FBX buffer exceeds QByteArray capacity")));
        }

        QByteArray out(static_cast<qsizetype>(m_buf.size()), Qt::Uninitialized);
        std::memcpy(out.data(), m_buf.data(), m_buf.size());
        return Core::Result<QByteArray>::success(std::move(out));
    }

private:
    std::vector<std::uint8_t> m_buf;

    void appendRaw(const void* data, std::size_t len) {
        if (len == 0) {
            return;
        }
        const auto* bytes = static_cast<const std::uint8_t*>(data);
        m_buf.insert(m_buf.end(), bytes, bytes + len);
    }

    void appendZeros(std::size_t count) {
        m_buf.insert(m_buf.end(), count, 0U);
    }

    void appendU8(std::uint8_t v) {
        m_buf.push_back(v);
    }

    void appendU32(std::uint32_t v) {
        std::uint8_t b[4];
        std::memcpy(b, &v, 4);
        appendRaw(b, 4);
    }

    void patchU32(std::size_t offset, std::uint32_t v) {
        std::memcpy(m_buf.data() + offset, &v, 4);
    }

    template <typename T>
    void appendArrayProp(char code, const std::vector<T>& vals) {
        const auto count = static_cast<std::uint32_t>(vals.size());
        const std::size_t rawBytes = vals.size() * sizeof(T);
        appendU8(static_cast<std::uint8_t>(code));
        appendU32(count);

        if (vals.size() >= kCompressThreshold && rawBytes > 0 &&
            rawBytes <= static_cast<std::size_t>(std::numeric_limits<uLong>::max())) {
            uLongf destLen = compressBound(static_cast<uLong>(rawBytes));
            std::vector<std::uint8_t> compressed(destLen);
            const int rc = compress2(
                compressed.data(),
                &destLen,
                reinterpret_cast<const Bytef*>(vals.data()),
                static_cast<uLong>(rawBytes),
                1);
            if (rc == Z_OK && destLen <= std::numeric_limits<std::uint32_t>::max()) {
                appendU32(1U); // zlib compressed
                appendU32(static_cast<std::uint32_t>(destLen));
                appendRaw(compressed.data(), destLen);
                return;
            }
        }

        appendU32(0U); // uncompressed
        appendU32(static_cast<std::uint32_t>(rawBytes));
        if (rawBytes > 0) {
            appendRaw(vals.data(), rawBytes);
        }
    }

    void writeProp(const FbxProp& prop) {
        switch (prop.type) {
        case 'Y': {
            appendU8('Y');
            const auto v = std::get<std::int16_t>(prop.value);
            appendRaw(&v, sizeof(v));
            break;
        }
        case 'C': {
            appendU8('C');
            appendU8(std::get<std::uint8_t>(prop.value));
            break;
        }
        case 'I': {
            appendU8('I');
            const auto v = std::get<std::int32_t>(prop.value);
            appendRaw(&v, sizeof(v));
            break;
        }
        case 'F': {
            appendU8('F');
            const auto v = std::get<float>(prop.value);
            appendRaw(&v, sizeof(v));
            break;
        }
        case 'D': {
            appendU8('D');
            const auto v = std::get<double>(prop.value);
            appendRaw(&v, sizeof(v));
            break;
        }
        case 'L': {
            appendU8('L');
            const auto v = std::get<std::int64_t>(prop.value);
            appendRaw(&v, sizeof(v));
            break;
        }
        case 'S': {
            appendU8('S');
            const auto& s = std::get<std::string>(prop.value);
            appendU32(static_cast<std::uint32_t>(s.size()));
            appendRaw(s.data(), s.size());
            break;
        }
        case 'R': {
            appendU8('R');
            const auto& r = std::get<FbxRawBytes>(prop.value);
            appendU32(static_cast<std::uint32_t>(r.data.size()));
            appendRaw(r.data.data(), r.data.size());
            break;
        }
        case 'd':
            appendArrayProp('d', std::get<std::vector<double>>(prop.value));
            break;
        case 'f':
            appendArrayProp('f', std::get<std::vector<float>>(prop.value));
            break;
        case 'i':
            appendArrayProp('i', std::get<std::vector<std::int32_t>>(prop.value));
            break;
        case 'l':
            appendArrayProp('l', std::get<std::vector<std::int64_t>>(prop.value));
            break;
        case 'b':
            appendArrayProp('b', std::get<std::vector<std::uint8_t>>(prop.value));
            break;
        default:
            break;
        }
    }

    bool writeNode(const FbxNode& node) {
        const std::size_t start = m_buf.size();
        appendZeros(12); // endOffset, numProperties, propertyListLen
        appendU8(static_cast<std::uint8_t>(std::min<std::size_t>(node.name.size(), 255)));
        appendRaw(node.name.data(), std::min<std::size_t>(node.name.size(), 255));

        const std::size_t propStart = m_buf.size();
        for (const auto& p : node.props) {
            writeProp(p);
        }
        const std::size_t propLen = m_buf.size() - propStart;

        // Emit children + 13-byte null sentinel if node has children OR is an empty 0-property block
        if (!node.children.empty() || (node.isBlock && node.props.empty())) {
            for (const auto& ch : node.children) {
                if (!writeNode(ch)) {
                    return false;
                }
            }
            appendZeros(13);
        }

        const std::size_t end = m_buf.size();
        if (end > std::numeric_limits<std::uint32_t>::max() ||
            propLen > std::numeric_limits<std::uint32_t>::max()) {
            return false;
        }
        patchU32(start, static_cast<std::uint32_t>(end));
        patchU32(start + 4, static_cast<std::uint32_t>(node.props.size()));
        patchU32(start + 8, static_cast<std::uint32_t>(propLen));
        return true;
    }
};

// ============================================================================
// Common FBX Header & Unified Identity GlobalSettings
// ============================================================================

std::vector<FbxNode> makeHeaderAndGlobals(
    std::int64_t timeSpanStart = 0,
    std::int64_t timeSpanStop = 0,
    const QString& activeAnimStack = {})
{
    std::vector<std::uint8_t> fileIdVec(kFbxFileId.begin(), kFbxFileId.end());

    // Unified identity GlobalSettings: +Z Up, +X Forward, +Y Left, UnitScaleFactor = 2.54
    std::vector<FbxNode> nodes;
    nodes.push_back(makeBlock("FBXHeaderExtension", {}, {
        makeLeaf("FBXHeaderVersion", {FbxProp::i32(1003)}),
        makeLeaf("FBXVersion", {FbxProp::i32(static_cast<std::int32_t>(kFbxVersion))}),
        makeLeaf("EncryptionType", {FbxProp::i32(0)}),
        makeBlock("CreationTimeStamp", {}, {
            makeLeaf("Version", {FbxProp::i32(1000)}),
            makeLeaf("Year", {FbxProp::i32(1970)}),
            makeLeaf("Month", {FbxProp::i32(1)}),
            makeLeaf("Day", {FbxProp::i32(1)}),
            makeLeaf("Hour", {FbxProp::i32(10)}),
            makeLeaf("Minute", {FbxProp::i32(0)}),
            makeLeaf("Second", {FbxProp::i32(0)}),
            makeLeaf("Millisecond", {FbxProp::i32(0)}),
        }),
        makeLeaf("Creator", {FbxProp::str(kFbxCreator)}),
    }));
    nodes.push_back(makeLeaf("FileId", {FbxProp::raw(std::move(fileIdVec))}));
    nodes.push_back(makeLeaf("CreationTime", {FbxProp::str(kFbxCreationTime)}));
    nodes.push_back(makeLeaf("Creator", {FbxProp::str(kFbxCreator)}));
    nodes.push_back(makeBlock("GlobalSettings", {}, {
        makeLeaf("Version", {FbxProp::i32(1000)}),
        makeBlock("Properties70", {}, {
            makeP("UpAxis", "int", "Integer", "", {FbxProp::i32(2)}),
            makeP("UpAxisSign", "int", "Integer", "", {FbxProp::i32(1)}),
            makeP("FrontAxis", "int", "Integer", "", {FbxProp::i32(0)}),
            makeP("FrontAxisSign", "int", "Integer", "", {FbxProp::i32(1)}),
            makeP("CoordAxis", "int", "Integer", "", {FbxProp::i32(1)}),
            makeP("CoordAxisSign", "int", "Integer", "", {FbxProp::i32(1)}),
            makeP("OriginalUpAxis", "int", "Integer", "", {FbxProp::i32(2)}),
            makeP("OriginalUpAxisSign", "int", "Integer", "", {FbxProp::i32(1)}),
            makeP("UnitScaleFactor", "double", "Number", "", {FbxProp::f64(2.54)}),
            makeP("OriginalUnitScaleFactor", "double", "Number", "", {FbxProp::f64(2.54)}),
            makeP("TimeMode", "enum", "", "", {FbxProp::i32(6)}),
            makeP("TimeSpanStart", "KTime", "Time", "", {FbxProp::i64(timeSpanStart)}),
            makeP("TimeSpanStop", "KTime", "Time", "", {FbxProp::i64(timeSpanStop)}),
        }),
    }));
    nodes.push_back(makeBlock("Documents", {}, {
        makeLeaf("Count", {FbxProp::i32(1)}),
        makeBlock("Document", {FbxProp::i64(1000001), FbxProp::str(""), FbxProp::str("Scene")}, {
            makeBlock("Properties70", {}, {
                makeP("SourceObject", "object", "", ""),
                makeP("ActiveAnimStackName", "KString", "", "", {FbxProp::str(activeAnimStack.toUtf8().toStdString())}),
            }),
            makeLeaf("RootNode", {FbxProp::i64(0)}),
        }),
    }));
    nodes.push_back(makeBlock("References", {}, {})); // Empty 0-prop block -> 13-byte null sentinel
    return nodes;
}

FbxNode makeFbxNodePropertyTemplate() {
    return makeBlock("PropertyTemplate", {FbxProp::str("FbxNode")}, {
        makeBlock("Properties70", {}, {
            makeP("Lcl Translation", "Lcl Translation", "", "A", {FbxProp::f64(0.0), FbxProp::f64(0.0), FbxProp::f64(0.0)}),
            makeP("Lcl Rotation", "Lcl Rotation", "", "A", {FbxProp::f64(0.0), FbxProp::f64(0.0), FbxProp::f64(0.0)}),
            makeP("Lcl Scaling", "Lcl Scaling", "", "A", {FbxProp::f64(1.0), FbxProp::f64(1.0), FbxProp::f64(1.0)}),
            makeP("RotationOrder", "enum", "", "", {FbxProp::i32(0)}),
            makeP("DefaultAttributeIndex", "int", "Integer", "", {FbxProp::i32(0)}),
        }),
    });
}

FbxNode makeConnOO(std::int64_t childId, std::int64_t parentId) {
    return makeLeaf("C", {FbxProp::str("OO"), FbxProp::i64(childId), FbxProp::i64(parentId)});
}

FbxNode makeConnOP(std::int64_t childId, std::int64_t parentId, const char* propName) {
    return makeLeaf("C", {FbxProp::str("OP"), FbxProp::i64(childId), FbxProp::i64(parentId), FbxProp::str(propName)});
}

void appendLimbNodes(
    const QVector<ModelBone>& bones,
    std::int64_t boneModelIdBase,
    std::int64_t boneAttrIdBase,
    std::vector<FbxNode>& objects,
    std::vector<FbxNode>& connections)
{
    const int nb = static_cast<int>(bones.size());
    for (int i = 0; i < nb; ++i) {
        const auto& b = bones[i];
        const std::int64_t bid = boneModelIdBase + i;
        const std::int64_t aid = boneAttrIdBase + i;
        const auto euler = quatToEulerXyzDeg(b.quat);

        objects.push_back(makeBlock(
            "NodeAttribute",
            {FbxProp::i64(aid), FbxProp::str(fbxObjName(b.name, "NodeAttribute")), FbxProp::str("LimbNode")},
            {makeLeaf("TypeFlags", {FbxProp::str("Skeleton")})}));

        objects.push_back(makeBlock(
            "Model",
            {FbxProp::i64(bid), FbxProp::str(fbxObjName(b.name, "Model")), FbxProp::str("LimbNode")},
            {
                makeLeaf("Version", {FbxProp::i32(232)}),
                makeBlock("Properties70", {}, {
                    makeP("Lcl Translation", "Lcl Translation", "", "A", {
                        FbxProp::f64(static_cast<double>(b.pos[0])),
                        FbxProp::f64(static_cast<double>(b.pos[1])),
                        FbxProp::f64(static_cast<double>(b.pos[2])),
                    }),
                    makeP("Lcl Rotation", "Lcl Rotation", "", "A", {
                        FbxProp::f64(euler[0]),
                        FbxProp::f64(euler[1]),
                        FbxProp::f64(euler[2]),
                    }),
                    makeP("Lcl Scaling", "Lcl Scaling", "", "A", {
                        FbxProp::f64(1.0), FbxProp::f64(1.0), FbxProp::f64(1.0),
                    }),
                    makeP("RotationOrder", "enum", "", "", {FbxProp::i32(0)}),
                    makeP("DefaultAttributeIndex", "int", "Integer", "", {FbxProp::i32(0)}),
                }),
                makeLeaf("Shading", {FbxProp::u8(static_cast<std::uint8_t>('T'))}),
                makeLeaf("Culling", {FbxProp::str("CullingOff")}),
            }));

        connections.push_back(makeConnOO(aid, bid));
        const std::int64_t parentId = (b.parentIndex >= 0 && b.parentIndex < nb && b.parentIndex != i)
            ? (boneModelIdBase + b.parentIndex)
            : 0;
        connections.push_back(makeConnOO(bid, parentId));
    }
}

struct UvKey {
    std::uint32_t uBits = 0;
    std::uint32_t vBits = 0;
    bool operator==(const UvKey& other) const noexcept {
        return uBits == other.uBits && vBits == other.vBits;
    }
};

std::size_t qHash(const UvKey& k, std::size_t seed = 0) noexcept {
    return ::qHash((static_cast<std::uint64_t>(k.uBits) << 32) | k.vBits, seed);
}

UvKey makeUvKey(float u, float v) {
    // Normalize -0.0f to +0.0f so deduplication is deterministic
    if (u == 0.0f) {
        u = 0.0f;
    }
    if (v == 0.0f) {
        v = 0.0f;
    }
    UvKey key;
    std::memcpy(&key.uBits, &u, sizeof(u));
    std::memcpy(&key.vBits, &v, sizeof(v));
    return key;
}

} // namespace

// ============================================================================
// ModelFbxWriter Public Methods
// ============================================================================

QString ModelFbxWriter::physicsHullGeometryName(int solidIndex, int hullIndex) {
    return QStringLiteral("solid_%1_hull_%2_geo").arg(solidIndex).arg(hullIndex);
}

Core::Result<QByteArray> ModelFbxWriter::buildRenderMeshFbx(
    const FbxRenderMeshWriteRequest& request,
    FbxWriteStats* stats)
{
    if (request.meshes.isEmpty()) {
        return Core::Result<QByteArray>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::InvalidArgument,
                QCoreApplication::translate("ModelFbxWriter", "Cannot write render FBX: no meshes provided")));
    }

    const QString meshName = request.meshName.isEmpty() ? QStringLiteral("mesh") : request.meshName;

    bool anyHasUv2 = false;
    for (const auto& mesh : request.meshes) {
        if (!mesh.cornerUv1.isEmpty()) {
            anyHasUv2 = true;
            break;
        }
    }

    std::vector<ModelVertex> combinedVerts;
    std::vector<double> flatV;
    std::vector<std::int32_t> flatPoly;
    std::vector<double> flatN;
    std::vector<double> flatUv0;
    std::vector<std::int32_t> uv0Idx;
    std::vector<double> flatUv1;
    std::vector<std::int32_t> uv1Idx;
    std::vector<std::int32_t> polyMats;

    QHash<UvKey, std::int32_t> uv0Map;
    QHash<UvKey, std::int32_t> uv1Map;
    QHash<int, std::int32_t> matIdxToLocal;
    QVector<int> usedMatIndices;

    // Merged flex channels keyed by channel name (preserving discovery order)
    struct MergedFlexChannel {
        QString name;
        std::vector<std::int32_t> indices;
        std::vector<double> posDeltas;
        std::vector<double> normalDeltas;
    };
    QVector<MergedFlexChannel> mergedFlexChannels;
    QHash<QString, int> flexNameToIdx;

    for (const auto& mesh : request.meshes) {
        if (mesh.vertices.isEmpty() || mesh.indices.size() < 3) {
            continue;
        }

        const auto vertOffset = static_cast<std::int32_t>(combinedVerts.size());
        combinedVerts.reserve(combinedVerts.size() + static_cast<std::size_t>(mesh.vertices.size()));
        flatV.reserve(flatV.size() + static_cast<std::size_t>(mesh.vertices.size()) * 3);
        for (const auto& v : mesh.vertices) {
            combinedVerts.push_back(v);
            flatV.push_back(static_cast<double>(v.pos[0]));
            flatV.push_back(static_cast<double>(v.pos[1]));
            flatV.push_back(static_cast<double>(v.pos[2]));
        }

        auto matIt = matIdxToLocal.find(mesh.materialIndex);
        std::int32_t localMatIdx = 0;
        if (matIt == matIdxToLocal.end()) {
            localMatIdx = static_cast<std::int32_t>(usedMatIndices.size());
            matIdxToLocal.insert(mesh.materialIndex, localMatIdx);
            usedMatIndices.push_back(mesh.materialIndex);
        } else {
            localMatIdx = matIt.value();
        }

        const int numCorners = static_cast<int>(mesh.indices.size()) - (static_cast<int>(mesh.indices.size()) % 3);
        const int numTris = numCorners / 3;
        flatPoly.reserve(flatPoly.size() + static_cast<std::size_t>(numCorners));
        flatN.reserve(flatN.size() + static_cast<std::size_t>(numCorners) * 3);
        uv0Idx.reserve(uv0Idx.size() + static_cast<std::size_t>(numCorners));
        if (anyHasUv2) {
            uv1Idx.reserve(uv1Idx.size() + static_cast<std::size_t>(numCorners));
        }
        polyMats.reserve(polyMats.size() + static_cast<std::size_t>(numTris));

        for (int t = 0; t < numTris; ++t) {
            const int c0 = t * 3;
            const int c1 = c0 + 1;
            const int c2 = c0 + 2;

            const std::int32_t i0 = vertOffset + mesh.indices[c0];
            const std::int32_t i1 = vertOffset + mesh.indices[c1];
            const std::int32_t i2 = vertOffset + mesh.indices[c2];
            flatPoly.push_back(i0);
            flatPoly.push_back(i1);
            flatPoly.push_back(~i2);
            polyMats.push_back(localMatIdx);

            for (int c = c0; c <= c2; ++c) {
                if (c < mesh.cornerNormals.size()) {
                    const auto& nrm = mesh.cornerNormals[c];
                    flatN.push_back(static_cast<double>(nrm[0]));
                    flatN.push_back(static_cast<double>(nrm[1]));
                    flatN.push_back(static_cast<double>(nrm[2]));
                } else {
                    flatN.push_back(0.0);
                    flatN.push_back(0.0);
                    flatN.push_back(1.0);
                }

                const std::array<float, 2> uv0 = (c < mesh.cornerUv0.size())
                    ? mesh.cornerUv0[c]
                    : std::array<float, 2>{0.0f, 0.0f};
                const UvKey k0 = makeUvKey(uv0[0], uv0[1]);
                auto it0 = uv0Map.find(k0);
                if (it0 == uv0Map.end()) {
                    const auto poolIdx = static_cast<std::int32_t>(flatUv0.size() / 2);
                    uv0Map.insert(k0, poolIdx);
                    flatUv0.push_back(static_cast<double>(uv0[0]));
                    flatUv0.push_back(static_cast<double>(uv0[1]));
                    uv0Idx.push_back(poolIdx);
                } else {
                    uv0Idx.push_back(it0.value());
                }

                if (anyHasUv2) {
                    const std::array<float, 2> uv1 = (c < mesh.cornerUv1.size())
                        ? mesh.cornerUv1[c]
                        : std::array<float, 2>{0.0f, 0.0f};
                    const UvKey k1 = makeUvKey(uv1[0], uv1[1]);
                    auto it1 = uv1Map.find(k1);
                    if (it1 == uv1Map.end()) {
                        const auto poolIdx = static_cast<std::int32_t>(flatUv1.size() / 2);
                        uv1Map.insert(k1, poolIdx);
                        flatUv1.push_back(static_cast<double>(uv1[0]));
                        flatUv1.push_back(static_cast<double>(uv1[1]));
                        uv1Idx.push_back(poolIdx);
                    } else {
                        uv1Idx.push_back(it1.value());
                    }
                }
            }
        }

        if (request.includeBlendShapes && !mesh.flexChannels.isEmpty()) {
            for (const auto& fc : mesh.flexChannels) {
                if (fc.deltas.isEmpty()) {
                    continue;
                }
                const QString chName = fc.name.isEmpty()
                    ? QStringLiteral("flex_%1").arg(fc.flexDescIndex)
                    : fc.name;
                int chIdx = -1;
                auto it = flexNameToIdx.find(chName);
                if (it == flexNameToIdx.end()) {
                    chIdx = static_cast<int>(mergedFlexChannels.size());
                    flexNameToIdx.insert(chName, chIdx);
                    MergedFlexChannel mfc;
                    mfc.name = chName;
                    mergedFlexChannels.push_back(std::move(mfc));
                } else {
                    chIdx = it.value();
                }

                auto& dst = mergedFlexChannels[chIdx];
                for (const auto& d : fc.deltas) {
                    if (d.vertexIndex < 0 || d.vertexIndex >= mesh.vertices.size()) {
                        continue;
                    }
                    dst.indices.push_back(vertOffset + d.vertexIndex);
                    dst.posDeltas.push_back(static_cast<double>(d.posDelta[0]));
                    dst.posDeltas.push_back(static_cast<double>(d.posDelta[1]));
                    dst.posDeltas.push_back(static_cast<double>(d.posDelta[2]));
                    dst.normalDeltas.push_back(static_cast<double>(d.normalDelta[0]));
                    dst.normalDeltas.push_back(static_cast<double>(d.normalDelta[1]));
                    dst.normalDeltas.push_back(static_cast<double>(d.normalDelta[2]));
                }
            }
        }
    }

    if (combinedVerts.empty() || flatPoly.empty()) {
        return Core::Result<QByteArray>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::CorruptedData,
                QCoreApplication::translate("ModelFbxWriter", "Cannot write render FBX: all meshes are empty")));
    }

    constexpr std::int64_t kGeoId = 1001;
    constexpr std::int64_t kMeshModelId = 2001;
    constexpr std::int64_t kMatIdBase = 3001;

    // Geometry children: ByPolygonVertex / Direct normals, UV0 ("map1") on Layer 0, optional UV1 ("map2") on Layer 1
    std::vector<FbxNode> geoChildren;
    geoChildren.push_back(makeLeaf("Vertices", {FbxProp::arrD(std::move(flatV))}));
    geoChildren.push_back(makeLeaf("PolygonVertexIndex", {FbxProp::arrI(std::move(flatPoly))}));
    geoChildren.push_back(makeLeaf("GeometryVersion", {FbxProp::i32(124)}));

    geoChildren.push_back(makeBlock("LayerElementNormal", {FbxProp::i32(0)}, {
        makeLeaf("Version", {FbxProp::i32(101)}),
        makeLeaf("Name", {FbxProp::str("")}),
        makeLeaf("MappingInformationType", {FbxProp::str("ByPolygonVertex")}),
        makeLeaf("ReferenceInformationType", {FbxProp::str("Direct")}),
        makeLeaf("Normals", {FbxProp::arrD(std::move(flatN))}),
    }));

    geoChildren.push_back(makeBlock("LayerElementUV", {FbxProp::i32(0)}, {
        makeLeaf("Version", {FbxProp::i32(101)}),
        makeLeaf("Name", {FbxProp::str("map1")}),
        makeLeaf("MappingInformationType", {FbxProp::str("ByPolygonVertex")}),
        makeLeaf("ReferenceInformationType", {FbxProp::str("IndexToDirect")}),
        makeLeaf("UV", {FbxProp::arrD(std::move(flatUv0))}),
        makeLeaf("UVIndex", {FbxProp::arrI(std::move(uv0Idx))}),
    }));

    if (anyHasUv2) {
        geoChildren.push_back(makeBlock("LayerElementUV", {FbxProp::i32(1)}, {
            makeLeaf("Version", {FbxProp::i32(101)}),
            makeLeaf("Name", {FbxProp::str("map2")}),
            makeLeaf("MappingInformationType", {FbxProp::str("ByPolygonVertex")}),
            makeLeaf("ReferenceInformationType", {FbxProp::str("IndexToDirect")}),
            makeLeaf("UV", {FbxProp::arrD(std::move(flatUv1))}),
            makeLeaf("UVIndex", {FbxProp::arrI(std::move(uv1Idx))}),
        }));
    }

    if (usedMatIndices.size() <= 1) {
        geoChildren.push_back(makeBlock("LayerElementMaterial", {FbxProp::i32(0)}, {
            makeLeaf("Version", {FbxProp::i32(101)}),
            makeLeaf("Name", {FbxProp::str("")}),
            makeLeaf("MappingInformationType", {FbxProp::str("AllSame")}),
            makeLeaf("ReferenceInformationType", {FbxProp::str("IndexToDirect")}),
            makeLeaf("Materials", {FbxProp::arrI({0})}),
        }));
    } else {
        geoChildren.push_back(makeBlock("LayerElementMaterial", {FbxProp::i32(0)}, {
            makeLeaf("Version", {FbxProp::i32(101)}),
            makeLeaf("Name", {FbxProp::str("")}),
            makeLeaf("MappingInformationType", {FbxProp::str("ByPolygon")}),
            makeLeaf("ReferenceInformationType", {FbxProp::str("IndexToDirect")}),
            makeLeaf("Materials", {FbxProp::arrI(std::move(polyMats))}),
        }));
    }

    geoChildren.push_back(makeBlock("Layer", {FbxProp::i32(0)}, {
        makeLeaf("Version", {FbxProp::i32(100)}),
        makeBlock("LayerElement", {}, {
            makeLeaf("Type", {FbxProp::str("LayerElementNormal")}),
            makeLeaf("TypedIndex", {FbxProp::i32(0)}),
        }),
        makeBlock("LayerElement", {}, {
            makeLeaf("Type", {FbxProp::str("LayerElementUV")}),
            makeLeaf("TypedIndex", {FbxProp::i32(0)}),
        }),
        makeBlock("LayerElement", {}, {
            makeLeaf("Type", {FbxProp::str("LayerElementMaterial")}),
            makeLeaf("TypedIndex", {FbxProp::i32(0)}),
        }),
    }));

    if (anyHasUv2) {
        geoChildren.push_back(makeBlock("Layer", {FbxProp::i32(1)}, {
            makeLeaf("Version", {FbxProp::i32(100)}),
            makeBlock("LayerElement", {}, {
                makeLeaf("Type", {FbxProp::str("LayerElementUV")}),
                makeLeaf("TypedIndex", {FbxProp::i32(1)}),
            }),
        }));
    }

    std::vector<FbxNode> objects;
    std::vector<FbxNode> connections;

    objects.push_back(makeBlock(
        "Geometry",
        {FbxProp::i64(kGeoId), FbxProp::str(fbxObjName(meshName + QStringLiteral("_geo"), "Geometry")), FbxProp::str("Mesh")},
        std::move(geoChildren)));

    objects.push_back(makeBlock(
        "Model",
        {FbxProp::i64(kMeshModelId), FbxProp::str(fbxObjName(meshName, "Model")), FbxProp::str("Mesh")},
        {
            makeLeaf("Version", {FbxProp::i32(232)}),
            makeBlock("Properties70", {}, {
                makeP("Lcl Translation", "Lcl Translation", "", "A", {FbxProp::f64(0.0), FbxProp::f64(0.0), FbxProp::f64(0.0)}),
                makeP("Lcl Rotation", "Lcl Rotation", "", "A", {FbxProp::f64(0.0), FbxProp::f64(0.0), FbxProp::f64(0.0)}),
                makeP("Lcl Scaling", "Lcl Scaling", "", "A", {FbxProp::f64(1.0), FbxProp::f64(1.0), FbxProp::f64(1.0)}),
                makeP("DefaultAttributeIndex", "int", "Integer", "", {FbxProp::i32(0)}),
            }),
            makeLeaf("Shading", {FbxProp::u8(static_cast<std::uint8_t>('T'))}),
            makeLeaf("Culling", {FbxProp::str("CullingOff")}),
        }));

    connections.push_back(makeConnOO(kMeshModelId, 0));
    connections.push_back(makeConnOO(kGeoId, kMeshModelId));

    for (int li = 0; li < usedMatIndices.size(); ++li) {
        const std::int64_t mid = kMatIdBase + li;
        const int s1MatIdx = usedMatIndices[li];
        const QString matName = (s1MatIdx >= 0 && s1MatIdx < request.materialNames.size() && !request.materialNames[s1MatIdx].isEmpty())
            ? request.materialNames[s1MatIdx]
            : QStringLiteral("mat_%1").arg(s1MatIdx);

        objects.push_back(makeBlock(
            "Material",
            {FbxProp::i64(mid), FbxProp::str(fbxObjName(matName, "Material")), FbxProp::str("")},
            {
                makeLeaf("Version", {FbxProp::i32(102)}),
                makeLeaf("ShadingModel", {FbxProp::str("phong")}),
                makeLeaf("MultiLayer", {FbxProp::i32(0)}),
                makeBlock("Properties70", {}, {
                    makeP("DiffuseColor", "Color", "", "A", {FbxProp::f64(0.8), FbxProp::f64(0.8), FbxProp::f64(0.8)}),
                }),
            }));
        connections.push_back(makeConnOO(mid, kMeshModelId));
    }

    std::int32_t nModels = 1;
    std::int32_t nGeometries = 1;
    std::int32_t nNodeAttrs = 0;
    std::int32_t nDeformers = 0;
    std::int32_t nPoses = 0;

    // Optional Skeleton + BindPose + Skin/Cluster
    if (request.includeSkeleton && !request.bones.isEmpty()) {
        const int nb = static_cast<int>(request.bones.size());
        const auto worldMats = computeBoneWorldMatrices(request.bones);
        constexpr std::int64_t kBoneModelIdBase = 10000;
        constexpr std::int64_t kBoneAttrIdBase = 20000;

        appendLimbNodes(request.bones, kBoneModelIdBase, kBoneAttrIdBase, objects, connections);
        nModels += nb;
        nNodeAttrs += nb;

        const std::vector<double> ident16 = mat4ToFbxColMajor(mat4Identity());
        std::vector<FbxNode> poseChildren;
        poseChildren.reserve(static_cast<std::size_t>(nb) + 4);
        poseChildren.push_back(makeLeaf("Type", {FbxProp::str("BindPose")}));
        poseChildren.push_back(makeLeaf("Version", {FbxProp::i32(100)}));
        poseChildren.push_back(makeLeaf("NbPoseNodes", {FbxProp::i32(1 + nb)}));
        poseChildren.push_back(makeBlock("PoseNode", {}, {
            makeLeaf("Node", {FbxProp::i64(kMeshModelId)}),
            makeLeaf("Matrix", {FbxProp::arrD(ident16)}),
        }));
        for (int i = 0; i < nb; ++i) {
            poseChildren.push_back(makeBlock("PoseNode", {}, {
                makeLeaf("Node", {FbxProp::i64(kBoneModelIdBase + i)}),
                makeLeaf("Matrix", {FbxProp::arrD(mat4ToFbxColMajor(worldMats[static_cast<std::size_t>(i)]))}),
            }));
        }
        objects.push_back(makeBlock(
            "Pose",
            {FbxProp::i64(30001), FbxProp::str(fbxObjName(QStringLiteral("BindPose"), "Pose")), FbxProp::str("BindPose")},
            std::move(poseChildren)));
        nPoses = 1;

        constexpr std::int64_t kSkinId = 40001;
        objects.push_back(makeBlock(
            "Deformer",
            {FbxProp::i64(kSkinId), FbxProp::str(fbxObjName(QStringLiteral("Skin"), "Deformer")), FbxProp::str("Skin")},
            {
                makeLeaf("Version", {FbxProp::i32(101)}),
                makeLeaf("Link_DeformAcuracy", {FbxProp::f64(50.0)}),
            }));
        connections.push_back(makeConnOO(kSkinId, kGeoId));
        nDeformers += 1;

        std::vector<std::vector<std::int32_t>> boneCpIndices(static_cast<std::size_t>(nb));
        std::vector<std::vector<double>> boneCpWeights(static_cast<std::size_t>(nb));
        for (std::size_t cpi = 0; cpi < combinedVerts.size(); ++cpi) {
            const auto& v = combinedVerts[cpi];
            const int count = std::clamp(v.numBones, 0, 4);
            for (int k = 0; k < count; ++k) {
                const int bi = v.boneIndices[static_cast<std::size_t>(k)];
                const float w = v.boneWeights[static_cast<std::size_t>(k)];
                if (w > 0.0f && bi >= 0 && bi < nb) {
                    boneCpIndices[static_cast<std::size_t>(bi)].push_back(static_cast<std::int32_t>(cpi));
                    boneCpWeights[static_cast<std::size_t>(bi)].push_back(static_cast<double>(w));
                }
            }
        }

        for (int i = 0; i < nb; ++i) {
            auto& idxs = boneCpIndices[static_cast<std::size_t>(i)];
            auto& wgts = boneCpWeights[static_cast<std::size_t>(i)];
            if (idxs.empty()) {
                continue;
            }
            const std::int64_t clusterId = 50000 + i;
            objects.push_back(makeBlock(
                "Deformer",
                {FbxProp::i64(clusterId),
                 FbxProp::str(fbxObjName(QStringLiteral("Cluster_%1").arg(request.bones[i].name), "SubDeformer")),
                 FbxProp::str("Cluster")},
                {
                    makeLeaf("Version", {FbxProp::i32(100)}),
                    makeLeaf("UserData", {FbxProp::str(""), FbxProp::str("")}),
                    makeLeaf("Indexes", {FbxProp::arrI(std::move(idxs))}),
                    makeLeaf("Weights", {FbxProp::arrD(std::move(wgts))}),
                    makeLeaf("Transform", {FbxProp::arrD(ident16)}),
                    makeLeaf("TransformLink", {FbxProp::arrD(mat4ToFbxColMajor(worldMats[static_cast<std::size_t>(i)]))}),
                }));
            connections.push_back(makeConnOO(clusterId, kSkinId));
            connections.push_back(makeConnOO(kBoneModelIdBase + i, clusterId));
            nDeformers += 1;
        }
    }

    // Optional BlendShapes (Deformer "BlendShape" -> Deformer "BlendShapeChannel" -> Geometry "Shape")
    bool hasBlendShapes = false;
    if (request.includeBlendShapes && !mergedFlexChannels.isEmpty()) {
        std::vector<MergedFlexChannel> nonEmptyChannels;
        for (auto& ch : mergedFlexChannels) {
            if (!ch.indices.empty()) {
                nonEmptyChannels.push_back(std::move(ch));
            }
        }
        if (!nonEmptyChannels.empty()) {
            hasBlendShapes = true;
            constexpr std::int64_t kBlendShapeId = 600001;
            objects.push_back(makeBlock(
                "Deformer",
                {FbxProp::i64(kBlendShapeId), FbxProp::str(fbxObjName(QStringLiteral("BlendShape"), "Deformer")), FbxProp::str("BlendShape")},
                {makeLeaf("Version", {FbxProp::i32(100)})}));
            connections.push_back(makeConnOO(kBlendShapeId, kGeoId));
            nDeformers += 1;

            for (std::size_t ci = 0; ci < nonEmptyChannels.size(); ++ci) {
                auto& ch = nonEmptyChannels[ci];
                const std::int64_t channelId = 610000 + static_cast<std::int64_t>(ci);
                const std::int64_t shapeId = 620000 + static_cast<std::int64_t>(ci);

                objects.push_back(makeBlock(
                    "Deformer",
                    {FbxProp::i64(channelId), FbxProp::str(fbxObjName(ch.name, "SubDeformer")), FbxProp::str("BlendShapeChannel")},
                    {
                        makeLeaf("Version", {FbxProp::i32(100)}),
                        makeLeaf("DeformPercent", {FbxProp::f64(0.0)}),
                        makeLeaf("FullWeights", {FbxProp::arrD({100.0})}),
                    }));
                objects.push_back(makeBlock(
                    "Geometry",
                    {FbxProp::i64(shapeId), FbxProp::str(fbxObjName(ch.name, "Geometry")), FbxProp::str("Shape")},
                    {
                        makeLeaf("Version", {FbxProp::i32(100)}),
                        makeLeaf("Indexes", {FbxProp::arrI(std::move(ch.indices))}),
                        makeLeaf("Vertices", {FbxProp::arrD(std::move(ch.posDeltas))}),
                        makeLeaf("Normals", {FbxProp::arrD(std::move(ch.normalDeltas))}),
                    }));
                connections.push_back(makeConnOO(channelId, kBlendShapeId));
                connections.push_back(makeConnOO(shapeId, channelId));
                nDeformers += 1;
                nGeometries += 1;
            }
        }
    }

    const auto nMaterials = static_cast<std::int32_t>(usedMatIndices.size());
    std::vector<FbxNode> defsChildren = {
        makeLeaf("Version", {FbxProp::i32(100)}),
        makeLeaf("Count", {FbxProp::i32(1 + nModels + nGeometries + nMaterials + nNodeAttrs + nDeformers + nPoses)}),
        makeBlock("ObjectType", {FbxProp::str("GlobalSettings")}, {makeLeaf("Count", {FbxProp::i32(1)})}),
        makeBlock("ObjectType", {FbxProp::str("Model")}, {
            makeLeaf("Count", {FbxProp::i32(nModels)}),
            makeFbxNodePropertyTemplate(),
        }),
        makeBlock("ObjectType", {FbxProp::str("Geometry")}, {
            makeLeaf("Count", {FbxProp::i32(nGeometries)}),
            makeBlock("PropertyTemplate", {FbxProp::str("FbxMesh")}, {}),
        }),
        makeBlock("ObjectType", {FbxProp::str("Material")}, {
            makeLeaf("Count", {FbxProp::i32(nMaterials)}),
            makeBlock("PropertyTemplate", {FbxProp::str("FbxSurfacePhong")}, {}),
        }),
    };
    if (nNodeAttrs > 0) {
        defsChildren.push_back(makeBlock("ObjectType", {FbxProp::str("NodeAttribute")}, {makeLeaf("Count", {FbxProp::i32(nNodeAttrs)})}));
    }
    if (nDeformers > 0) {
        defsChildren.push_back(makeBlock("ObjectType", {FbxProp::str("Deformer")}, {makeLeaf("Count", {FbxProp::i32(nDeformers)})}));
    }
    if (nPoses > 0) {
        defsChildren.push_back(makeBlock("ObjectType", {FbxProp::str("Pose")}, {makeLeaf("Count", {FbxProp::i32(nPoses)})}));
    }

    auto rootNodes = makeHeaderAndGlobals();
    rootNodes.push_back(makeBlock("Definitions", {}, std::move(defsChildren)));
    rootNodes.push_back(makeBlock("Objects", {}, std::move(objects)));
    rootNodes.push_back(makeBlock("Connections", {}, std::move(connections)));

    FbxBinSerializer serializer;
    auto built = serializer.build(rootNodes);
    if (!built.isSuccess()) {
        return built;
    }

    if (stats) {
        stats->byteSize = built.value().size();
        stats->controlPointCount = static_cast<int>(combinedVerts.size());
        stats->triangleCount = static_cast<int>(polyMats.size());
        stats->hullCount = 0;
        stats->frameCount = 0;
        stats->hasUv2 = anyHasUv2;
        stats->hasBlendShapes = hasBlendShapes;
    }

    return built;
}

Core::Result<FbxWriteStats> ModelFbxWriter::writeRenderMeshFbx(
    const Core::Path::FilesystemPath& outPath,
    const FbxRenderMeshWriteRequest& request,
    const Core::Path::FilesystemPath& expectedBaseDir)
{
    if (outPath.isEmpty()) {
        return Core::Result<FbxWriteStats>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::InvalidArgument,
                QCoreApplication::translate("ModelFbxWriter", "Render FBX output path is empty")));
    }

    Core::Error::ExecutionContext ctx{
        .stage = QStringLiteral("Writing render mesh FBX"),
        .resourcePath = request.meshName,
        .targetPath = outPath.toString(),
    };

    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<FbxWriteStats> {
        FbxWriteStats stats;
        auto built = buildRenderMeshFbx(request, &stats);
        if (!built.isSuccess()) {
            return Core::Result<FbxWriteStats>::failure(built.error(), built.message());
        }
        Core::FileSystem::AtomicFile::writeAtomic(outPath.toString(), built.value(), expectedBaseDir);
        return Core::Result<FbxWriteStats>::success(stats);
    }, ctx, QCoreApplication::translate("ModelFbxWriter", "Failed to write render mesh FBX file"));
}

Core::Result<QByteArray> ModelFbxWriter::buildPhysicsFbx(
    const ModelPhysicsData& physics,
    FbxWriteStats* stats)
{
    if (physics.isEmpty()) {
        return Core::Result<QByteArray>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::InvalidArgument,
                QCoreApplication::translate("ModelFbxWriter", "Cannot write physics FBX: physics data is empty")));
    }

    std::vector<FbxNode> objects;
    std::vector<FbxNode> connections;
    int hullCount = 0;
    int totalVerts = 0;
    int totalTris = 0;

    for (int si = 0; si < physics.solids.size(); ++si) {
        const auto& solid = physics.solids[si];
        for (int hi = 0; hi < solid.hulls.size(); ++hi) {
            const auto& hull = solid.hulls[hi];
            if (hull.vertices.isEmpty() || hull.indices.size() < 3) {
                continue;
            }

            const QString modelName = QStringLiteral("solid_%1_hull_%2").arg(si).arg(hi);
            const QString geoName = physicsHullGeometryName(si, hi);
            const std::int64_t gid = 10000 + hullCount;
            const std::int64_t mid = 20000 + hullCount;

            std::vector<double> flatV;
            flatV.reserve(static_cast<std::size_t>(hull.vertices.size()) * 3);
            for (const auto& v : hull.vertices) {
                flatV.push_back(static_cast<double>(v[0]));
                flatV.push_back(static_cast<double>(v[1]));
                flatV.push_back(static_cast<double>(v[2]));
            }

            const int numCorners = static_cast<int>(hull.indices.size()) - (static_cast<int>(hull.indices.size()) % 3);
            std::vector<std::int32_t> flatPoly;
            flatPoly.reserve(static_cast<std::size_t>(numCorners));
            for (int c = 0; c < numCorners; c += 3) {
                flatPoly.push_back(hull.indices[c]);
                flatPoly.push_back(hull.indices[c + 1]);
                flatPoly.push_back(~hull.indices[c + 2]);
            }

            objects.push_back(makeBlock(
                "Geometry",
                {FbxProp::i64(gid), FbxProp::str(fbxObjName(geoName, "Geometry")), FbxProp::str("Mesh")},
                {
                    makeLeaf("Vertices", {FbxProp::arrD(std::move(flatV))}),
                    makeLeaf("PolygonVertexIndex", {FbxProp::arrI(std::move(flatPoly))}),
                    makeLeaf("GeometryVersion", {FbxProp::i32(124)}),
                }));

            objects.push_back(makeBlock(
                "Model",
                {FbxProp::i64(mid), FbxProp::str(fbxObjName(modelName, "Model")), FbxProp::str("Mesh")},
                {
                    makeLeaf("Version", {FbxProp::i32(232)}),
                    makeBlock("Properties70", {}, {
                        makeP("Lcl Translation", "Lcl Translation", "", "A", {FbxProp::f64(0.0), FbxProp::f64(0.0), FbxProp::f64(0.0)}),
                        makeP("Lcl Rotation", "Lcl Rotation", "", "A", {FbxProp::f64(0.0), FbxProp::f64(0.0), FbxProp::f64(0.0)}),
                        makeP("Lcl Scaling", "Lcl Scaling", "", "A", {FbxProp::f64(1.0), FbxProp::f64(1.0), FbxProp::f64(1.0)}),
                        makeP("DefaultAttributeIndex", "int", "Integer", "", {FbxProp::i32(0)}),
                    }),
                    makeLeaf("Shading", {FbxProp::u8(static_cast<std::uint8_t>('T'))}),
                    makeLeaf("Culling", {FbxProp::str("CullingOff")}),
                }));

            connections.push_back(makeConnOO(mid, 0));
            connections.push_back(makeConnOO(gid, mid));

            totalVerts += static_cast<int>(hull.vertices.size());
            totalTris += numCorners / 3;
            ++hullCount;
        }
    }

    if (hullCount == 0) {
        return Core::Result<QByteArray>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::CorruptedData,
                QCoreApplication::translate("ModelFbxWriter", "Cannot write physics FBX: no valid convex hulls found")));
    }

    std::vector<FbxNode> defsChildren = {
        makeLeaf("Version", {FbxProp::i32(100)}),
        makeLeaf("Count", {FbxProp::i32(1 + 2 * hullCount)}),
        makeBlock("ObjectType", {FbxProp::str("GlobalSettings")}, {makeLeaf("Count", {FbxProp::i32(1)})}),
        makeBlock("ObjectType", {FbxProp::str("Model")}, {
            makeLeaf("Count", {FbxProp::i32(hullCount)}),
            makeFbxNodePropertyTemplate(),
        }),
        makeBlock("ObjectType", {FbxProp::str("Geometry")}, {
            makeLeaf("Count", {FbxProp::i32(hullCount)}),
            makeBlock("PropertyTemplate", {FbxProp::str("FbxMesh")}, {}),
        }),
    };

    auto rootNodes = makeHeaderAndGlobals();
    rootNodes.push_back(makeBlock("Definitions", {}, std::move(defsChildren)));
    rootNodes.push_back(makeBlock("Objects", {}, std::move(objects)));
    rootNodes.push_back(makeBlock("Connections", {}, std::move(connections)));

    FbxBinSerializer serializer;
    auto built = serializer.build(rootNodes);
    if (!built.isSuccess()) {
        return built;
    }

    if (stats) {
        stats->byteSize = built.value().size();
        stats->controlPointCount = totalVerts;
        stats->triangleCount = totalTris;
        stats->hullCount = hullCount;
        stats->frameCount = 0;
        stats->hasUv2 = false;
        stats->hasBlendShapes = false;
    }

    return built;
}

Core::Result<FbxWriteStats> ModelFbxWriter::writePhysicsFbx(
    const Core::Path::FilesystemPath& outPath,
    const ModelPhysicsData& physics,
    const Core::Path::FilesystemPath& expectedBaseDir)
{
    if (outPath.isEmpty()) {
        return Core::Result<FbxWriteStats>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::InvalidArgument,
                QCoreApplication::translate("ModelFbxWriter", "Physics FBX output path is empty")));
    }

    Core::Error::ExecutionContext ctx{
        .stage = QStringLiteral("Writing physics FBX"),
        .targetPath = outPath.toString(),
    };

    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<FbxWriteStats> {
        FbxWriteStats stats;
        auto built = buildPhysicsFbx(physics, &stats);
        if (!built.isSuccess()) {
            return Core::Result<FbxWriteStats>::failure(built.error(), built.message());
        }
        Core::FileSystem::AtomicFile::writeAtomic(outPath.toString(), built.value(), expectedBaseDir);
        return Core::Result<FbxWriteStats>::success(stats);
    }, ctx, QCoreApplication::translate("ModelFbxWriter", "Failed to write physics FBX file"));
}

Core::Result<QByteArray> ModelFbxWriter::buildAnimationFbx(
    const QVector<ModelBone>& bones,
    const ModelSequence& sequence,
    FbxWriteStats* stats)
{
    if (bones.isEmpty()) {
        return Core::Result<QByteArray>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::InvalidArgument,
                QCoreApplication::translate("ModelFbxWriter", "Cannot write animation FBX: skeleton has no bones")));
    }

    const QString animName = sequence.name.isEmpty() ? QStringLiteral("anim") : sequence.name;
    const double fps = (sequence.fps > 0.0f) ? static_cast<double>(sequence.fps) : 30.0;
    const int nf = std::max(1, sequence.numFrames);

    const std::int64_t tStart = 0;
    const std::int64_t tStop = (nf > 1)
        ? static_cast<std::int64_t>(std::llround(static_cast<double>(nf - 1) * static_cast<double>(kFbxKTimeOneSecond) / fps))
        : 0;

    std::vector<std::int64_t> keyTimes;
    keyTimes.reserve(static_cast<std::size_t>(nf));
    for (int f = 0; f < nf; ++f) {
        keyTimes.push_back(static_cast<std::int64_t>(
            std::llround(static_cast<double>(f) * static_cast<double>(kFbxKTimeOneSecond) / fps)));
    }

    std::vector<FbxNode> objects;
    std::vector<FbxNode> connections;
    constexpr std::int64_t kBoneModelIdBase = 10000;
    constexpr std::int64_t kBoneAttrIdBase = 20000;
    appendLimbNodes(bones, kBoneModelIdBase, kBoneAttrIdBase, objects, connections);

    constexpr std::int64_t kStackId = 60001;
    constexpr std::int64_t kLayerId = 60002;
    objects.push_back(makeBlock(
        "AnimationStack",
        {FbxProp::i64(kStackId), FbxProp::str(fbxObjName(animName, "AnimStack")), FbxProp::str("")},
        {makeBlock("Properties70", {}, {
            makeP("LocalStart", "KTime", "Time", "", {FbxProp::i64(tStart)}),
            makeP("LocalStop", "KTime", "Time", "", {FbxProp::i64(tStop)}),
            makeP("ReferenceStart", "KTime", "Time", "", {FbxProp::i64(tStart)}),
            makeP("ReferenceStop", "KTime", "Time", "", {FbxProp::i64(tStop)}),
        })}));

    // CRITICAL: AnimationLayer MUST specify Weight = 100.0 so libfbxsdk evaluates curves
    objects.push_back(makeBlock(
        "AnimationLayer",
        {FbxProp::i64(kLayerId), FbxProp::str(fbxObjName(QStringLiteral("BaseLayer"), "AnimLayer")), FbxProp::str("")},
        {makeBlock("Properties70", {}, {
            makeP("Weight", "Number", "", "A", {FbxProp::f64(100.0)}),
            makeP("Mute", "bool", "", "", {FbxProp::i32(0)}),
            makeP("Solo", "bool", "", "", {FbxProp::i32(0)}),
            makeP("Lock", "bool", "", "", {FbxProp::i32(0)}),
            makeP("BlendMode", "enum", "", "", {FbxProp::i32(0)}),
            makeP("RotationAccumulationMode", "enum", "", "", {FbxProp::i32(0)}),
            makeP("ScaleAccumulationMode", "enum", "", "", {FbxProp::i32(0)}),
        })}));
    connections.push_back(makeConnOO(kLayerId, kStackId));

    // Index tracks by bone index and fallback by bone name
    QHash<int, const ModelAnimTrack*> trackByIndex;
    QHash<QString, const ModelAnimTrack*> trackByName;
    for (const auto& tr : sequence.tracks) {
        if (tr.boneIndex >= 0) {
            trackByIndex.insert(tr.boneIndex, &tr);
        }
        if (!tr.boneName.isEmpty()) {
            trackByName.insert(tr.boneName, &tr);
        }
    }

    std::int32_t nCurveNodes = 0;
    std::int32_t nCurves = 0;
    std::int64_t nextId = 70000;
    const int nb = static_cast<int>(bones.size());

    auto emitCurveTriple = [&](std::int64_t boneModelId,
                               const char* propName,
                               const char* cnName,
                               std::vector<float>& xs,
                               std::vector<float>& ys,
                               std::vector<float>& zs) {
        const std::int64_t cnId = nextId++;
        ++nCurveNodes;
        objects.push_back(makeBlock(
            "AnimationCurveNode",
            {FbxProp::i64(cnId), FbxProp::str(fbxObjName(QString::fromLatin1(cnName), "AnimCurveNode")), FbxProp::str("")},
            {makeBlock("Properties70", {}, {
                makeP("d|X", "Number", "", "A", {FbxProp::f64(static_cast<double>(xs[0]))}),
                makeP("d|Y", "Number", "", "A", {FbxProp::f64(static_cast<double>(ys[0]))}),
                makeP("d|Z", "Number", "", "A", {FbxProp::f64(static_cast<double>(zs[0]))}),
            })}));
        connections.push_back(makeConnOO(cnId, kLayerId));
        connections.push_back(makeConnOP(cnId, boneModelId, propName));

        const std::array<std::pair<const char*, std::vector<float>*>, 3> channels = {{
            {"d|X", &xs},
            {"d|Y", &ys},
            {"d|Z", &zs},
        }};
        for (const auto& [axisLabel, valsPtr] : channels) {
            const std::int64_t curveId = nextId++;
            ++nCurves;
            objects.push_back(makeBlock(
                "AnimationCurve",
                {FbxProp::i64(curveId), FbxProp::str(fbxObjName(QString(), "AnimCurve")), FbxProp::str("")},
                {
                    makeLeaf("Default", {FbxProp::f64(static_cast<double>((*valsPtr)[0]))}),
                    makeLeaf("KeyVer", {FbxProp::i32(4008)}),
                    makeLeaf("KeyTime", {FbxProp::arrL(keyTimes)}),
                    makeLeaf("KeyValueFloat", {FbxProp::arrF(std::move(*valsPtr))}),
                    makeLeaf("KeyAttrFlags", {FbxProp::arrI({24840})}),
                    makeLeaf("KeyAttrDataFloat", {FbxProp::arrF({0.0f, 0.0f, 0.0f, 0.0f})}),
                    makeLeaf("KeyAttrRefCount", {FbxProp::arrI({nf})}),
                }));
            connections.push_back(makeConnOP(curveId, cnId, axisLabel));
        }
    };

    for (int bi = 0; bi < nb; ++bi) {
        const auto& bone = bones[bi];
        const ModelAnimTrack* track = trackByIndex.value(bi, nullptr);
        if (!track) {
            track = trackByName.value(bone.name, nullptr);
        }

        const auto bindEuler = quatToEulerXyzDeg(bone.quat);
        std::vector<float> txs(static_cast<std::size_t>(nf));
        std::vector<float> tys(static_cast<std::size_t>(nf));
        std::vector<float> tzs(static_cast<std::size_t>(nf));
        std::vector<float> rxs(static_cast<std::size_t>(nf));
        std::vector<float> rys(static_cast<std::size_t>(nf));
        std::vector<float> rzs(static_cast<std::size_t>(nf));

        std::array<double, 3> prevEuler{};
        bool hasPrevEuler = false;

        for (int f = 0; f < nf; ++f) {
            std::array<float, 3> p = bone.pos;
            if (track && !track->positions.isEmpty()) {
                p = track->positions[std::min(f, static_cast<int>(track->positions.size()) - 1)];
            }
            txs[static_cast<std::size_t>(f)] = p[0];
            tys[static_cast<std::size_t>(f)] = p[1];
            tzs[static_cast<std::size_t>(f)] = p[2];

            std::array<double, 3> e = bindEuler;
            if (track && !track->eulerXyzDeg.isEmpty()) {
                const auto& ef = track->eulerXyzDeg[std::min(f, static_cast<int>(track->eulerXyzDeg.size()) - 1)];
                e = {static_cast<double>(ef[0]), static_cast<double>(ef[1]), static_cast<double>(ef[2])};
            }
            if (hasPrevEuler) {
                e = unwrapEulerDeg(prevEuler, e);
            }
            prevEuler = e;
            hasPrevEuler = true;

            rxs[static_cast<std::size_t>(f)] = static_cast<float>(e[0]);
            rys[static_cast<std::size_t>(f)] = static_cast<float>(e[1]);
            rzs[static_cast<std::size_t>(f)] = static_cast<float>(e[2]);
        }

        const std::int64_t bid = kBoneModelIdBase + bi;
        emitCurveTriple(bid, "Lcl Translation", "T", txs, tys, tzs);
        emitCurveTriple(bid, "Lcl Rotation", "R", rxs, rys, rzs);
    }

    std::vector<FbxNode> defsChildren = {
        makeLeaf("Version", {FbxProp::i32(100)}),
        makeLeaf("Count", {FbxProp::i32(1 + nb + nb + 1 + 1 + nCurveNodes + nCurves)}),
        makeBlock("ObjectType", {FbxProp::str("GlobalSettings")}, {makeLeaf("Count", {FbxProp::i32(1)})}),
        makeBlock("ObjectType", {FbxProp::str("Model")}, {
            makeLeaf("Count", {FbxProp::i32(nb)}),
            makeFbxNodePropertyTemplate(),
        }),
        makeBlock("ObjectType", {FbxProp::str("NodeAttribute")}, {makeLeaf("Count", {FbxProp::i32(nb)})}),
        makeBlock("ObjectType", {FbxProp::str("AnimationStack")}, {
            makeLeaf("Count", {FbxProp::i32(1)}),
            makeBlock("PropertyTemplate", {FbxProp::str("FbxAnimStack")}, {
                makeBlock("Properties70", {}, {
                    makeP("Description", "KString", "", "", {FbxProp::str("")}),
                    makeP("LocalStart", "KTime", "Time", "", {FbxProp::i64(0)}),
                    makeP("LocalStop", "KTime", "Time", "", {FbxProp::i64(0)}),
                    makeP("ReferenceStart", "KTime", "Time", "", {FbxProp::i64(0)}),
                    makeP("ReferenceStop", "KTime", "Time", "", {FbxProp::i64(0)}),
                }),
            }),
        }),
        makeBlock("ObjectType", {FbxProp::str("AnimationLayer")}, {
            makeLeaf("Count", {FbxProp::i32(1)}),
            makeBlock("PropertyTemplate", {FbxProp::str("FbxAnimLayer")}, {
                makeBlock("Properties70", {}, {
                    makeP("Weight", "Number", "", "A", {FbxProp::f64(100.0)}),
                    makeP("Mute", "bool", "", "", {FbxProp::i32(0)}),
                    makeP("Solo", "bool", "", "", {FbxProp::i32(0)}),
                    makeP("Lock", "bool", "", "", {FbxProp::i32(0)}),
                    makeP("BlendMode", "enum", "", "", {FbxProp::i32(0)}),
                    makeP("RotationAccumulationMode", "enum", "", "", {FbxProp::i32(0)}),
                    makeP("ScaleAccumulationMode", "enum", "", "", {FbxProp::i32(0)}),
                }),
            }),
        }),
        makeBlock("ObjectType", {FbxProp::str("AnimationCurveNode")}, {
            makeLeaf("Count", {FbxProp::i32(nCurveNodes)}),
            makeBlock("PropertyTemplate", {FbxProp::str("FbxAnimCurveNode")}, {
                makeBlock("Properties70", {}, {
                    makeP("d", "Compound", "", ""),
                }),
            }),
        }),
        makeBlock("ObjectType", {FbxProp::str("AnimationCurve")}, {makeLeaf("Count", {FbxProp::i32(nCurves)})}),
    };

    const std::string animNameUtf8 = animName.toUtf8().toStdString();
    FbxNode takesNode = makeBlock("Takes", {}, {
        makeLeaf("Current", {FbxProp::str(animNameUtf8)}),
        makeBlock("Take", {FbxProp::str(animNameUtf8)}, {
            makeLeaf("FileName", {FbxProp::str(animNameUtf8 + ".tak")}),
            makeLeaf("LocalTime", {FbxProp::i64(tStart), FbxProp::i64(tStop)}),
            makeLeaf("ReferenceTime", {FbxProp::i64(tStart), FbxProp::i64(tStop)}),
        }),
    });

    auto rootNodes = makeHeaderAndGlobals(tStart, tStop, animName);
    rootNodes.push_back(makeBlock("Definitions", {}, std::move(defsChildren)));
    rootNodes.push_back(makeBlock("Objects", {}, std::move(objects)));
    rootNodes.push_back(makeBlock("Connections", {}, std::move(connections)));
    rootNodes.push_back(std::move(takesNode));

    FbxBinSerializer serializer;
    auto built = serializer.build(rootNodes);
    if (!built.isSuccess()) {
        return built;
    }

    if (stats) {
        stats->byteSize = built.value().size();
        stats->controlPointCount = 0;
        stats->triangleCount = 0;
        stats->hullCount = 0;
        stats->frameCount = nf;
        stats->hasUv2 = false;
        stats->hasBlendShapes = false;
    }

    return built;
}

Core::Result<FbxWriteStats> ModelFbxWriter::writeAnimationFbx(
    const Core::Path::FilesystemPath& outPath,
    const QVector<ModelBone>& bones,
    const ModelSequence& sequence,
    const Core::Path::FilesystemPath& expectedBaseDir)
{
    if (outPath.isEmpty()) {
        return Core::Result<FbxWriteStats>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::InvalidArgument,
                QCoreApplication::translate("ModelFbxWriter", "Animation FBX output path is empty")));
    }

    Core::Error::ExecutionContext ctx{
        .stage = QStringLiteral("Writing animation FBX"),
        .resourcePath = sequence.name,
        .targetPath = outPath.toString(),
    };

    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<FbxWriteStats> {
        FbxWriteStats stats;
        auto built = buildAnimationFbx(bones, sequence, &stats);
        if (!built.isSuccess()) {
            return Core::Result<FbxWriteStats>::failure(built.error(), built.message());
        }
        Core::FileSystem::AtomicFile::writeAtomic(outPath.toString(), built.value(), expectedBaseDir);
        return Core::Result<FbxWriteStats>::success(stats);
    }, ctx, QCoreApplication::translate("ModelFbxWriter", "Failed to write animation FBX file"));
}

} // namespace Domain::Model
