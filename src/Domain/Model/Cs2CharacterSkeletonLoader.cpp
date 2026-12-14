#include "Domain/Model/Cs2CharacterSkeletonLoader.h"

#include <array>
#include <cmath>
#include <memory>
#include <vector>

#include <QCoreApplication>
#include <QDir>
#include <QHash>

#include "Core/Error/ErrorCode.h"
#include "Core/Process/ProcessOptions.h"
#include "Core/Process/ProcessRunner.h"
#include "Domain/Tool/Cs2PathLayout.h"

namespace Domain::Model {

namespace {

constexpr double kPi = 3.14159265358979323846;

// ============================================================================
// Quaternion & Matrix Math Helpers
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

Quatd quatNormalize(const Quatd& q) noexcept
{
    const double len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (len < 1e-12) {
        return {0.0, 0.0, 0.0, 1.0};
    }
    const double inv = 1.0 / len;
    return {q.x * inv, q.y * inv, q.z * inv, q.w * inv};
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
    const Quatd qConj{-q.x, -q.y, -q.z, q.w};
    const Quatd r = quatMul(quatMul(q, qv), qConj);
    return {r.x, r.y, r.z};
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

void computeBoneDerivedFields(QVector<ModelBone>& bones)
{
    const int n = bones.size();
    std::vector<Vec3d> worldPos(static_cast<size_t>(n));
    std::vector<Quatd> worldQuat(static_cast<size_t>(n));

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

        const Vec3d localP{b.pos[0], b.pos[1], b.pos[2]};
        if (b.parentIndex >= 0 && b.parentIndex < i) {
            const Vec3d& pp = worldPos[static_cast<size_t>(b.parentIndex)];
            const Quatd& pq = worldQuat[static_cast<size_t>(b.parentIndex)];
            const Vec3d rotP = quatRotateVec(pq, localP);
            worldPos[static_cast<size_t>(i)] = {pp.x + rotP.x, pp.y + rotP.y, pp.z + rotP.z};
            worldQuat[static_cast<size_t>(i)] = quatNormalize(quatMul(pq, localQ));
        } else {
            worldPos[static_cast<size_t>(i)] = localP;
            worldQuat[static_cast<size_t>(i)] = localQ;
        }

        // Inverse world matrix (3x4 row-major): R^T and -R^T * worldPos
        double rot[3][3];
        quatToRotMatrix3x3(worldQuat[static_cast<size_t>(i)], rot);
        const Vec3d& wp = worldPos[static_cast<size_t>(i)];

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

// ============================================================================
// Text KV3 Parser (for `resourceinfo.exe -b DATA -baremode` output)
// ============================================================================

struct RawParsedData {
    QVector<QString> boneNames;
    QVector<int> parents;
    QVector<int> flags;
    QVector<std::array<float, 3>> positions;
    QVector<std::array<float, 4>> rotations;
    QVector<ModelAnimGraph2Binding> animGraphs;
    QVector<QString> nmSkeletonPaths;
};

class Kv3TextSkeletonParser {
public:
    explicit Kv3TextSkeletonParser(QStringView text) noexcept
        : m_text(text)
    {}

    Core::Result<RawParsedData> parse()
    {
        skipWsAndComments();
        if (!consumeChar(u'{')) {
            return Core::Result<RawParsedData>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "resourceinfo KV3 output does not start with an object."));
        }

        while (true) {
            skipWsAndComments();
            if (consumeChar(u'}')) {
                break;
            }
            QString key;
            if (!readKey(key) || !consumeChar(u'=')) {
                return Core::Result<RawParsedData>::failure(
                    Core::Error::ErrorCode::CorruptedData,
                    QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Malformed root property in resourceinfo KV3 output."));
            }

            if (key == QLatin1String("m_modelSkeleton")) {
                if (!parseModelSkeleton()) {
                    return Core::Result<RawParsedData>::failure(
                        Core::Error::ErrorCode::CorruptedData,
                        QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Failed to parse m_modelSkeleton from resourceinfo KV3 output."));
                }
            } else if (key == QLatin1String("m_animGraph2Refs")) {
                if (!parseAnimGraph2Refs()) {
                    return Core::Result<RawParsedData>::failure(
                        Core::Error::ErrorCode::CorruptedData,
                        QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Failed to parse m_animGraph2Refs from resourceinfo KV3 output."));
                }
            } else if (key == QLatin1String("m_vecNmSkeletonRefs")) {
                if (!readStringArray(m_data.nmSkeletonPaths)) {
                    return Core::Result<RawParsedData>::failure(
                        Core::Error::ErrorCode::CorruptedData,
                        QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Failed to parse m_vecNmSkeletonRefs from resourceinfo KV3 output."));
                }
            } else {
                if (!skipValue(0)) {
                    return Core::Result<RawParsedData>::failure(
                        Core::Error::ErrorCode::CorruptedData,
                        QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Failed to skip property '%1' in resourceinfo KV3 output.").arg(key));
                }
            }

            skipWsAndComments();
            consumeChar(u',');
        }

        if (!m_foundSkeleton || m_data.boneNames.isEmpty()) {
            return Core::Result<RawParsedData>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "No m_modelSkeleton found in resourceinfo KV3 output."));
        }

        return Core::Result<RawParsedData>::success(std::move(m_data));
    }

private:
    bool atEnd() const noexcept { return m_pos >= m_text.size(); }

    QChar peek() const noexcept { return atEnd() ? QChar() : m_text[m_pos]; }

    void skipWsAndComments() noexcept
    {
        while (!atEnd()) {
            const QChar ch = m_text[m_pos];
            if (ch.isSpace()) {
                ++m_pos;
                continue;
            }
            if (ch == u'/' && m_pos + 1 < m_text.size()) {
                const QChar next = m_text[m_pos + 1];
                if (next == u'/') {
                    m_pos += 2;
                    while (!atEnd() && m_text[m_pos] != u'\n') {
                        ++m_pos;
                    }
                    continue;
                }
                if (next == u'*') {
                    m_pos += 2;
                    while (m_pos + 1 < m_text.size() &&
                           !(m_text[m_pos] == u'*' && m_text[m_pos + 1] == u'/')) {
                        ++m_pos;
                    }
                    m_pos = (m_pos + 1 < m_text.size()) ? (m_pos + 2) : m_text.size();
                    continue;
                }
            }
            if (m_text.mid(m_pos, 4) == QLatin1String("<!--")) {
                const qsizetype endIdx = m_text.indexOf(QLatin1String("-->"), m_pos + 4);
                m_pos = (endIdx >= 0) ? (endIdx + 3) : m_text.size();
                continue;
            }
            break;
        }
    }

    bool consumeChar(QChar expected) noexcept
    {
        skipWsAndComments();
        if (!atEnd() && m_text[m_pos] == expected) {
            ++m_pos;
            return true;
        }
        return false;
    }

    bool readQuotedString(QString& out)
    {
        skipWsAndComments();
        if (atEnd() || m_text[m_pos] != u'"') {
            return false;
        }
        ++m_pos;
        out.clear();
        while (!atEnd()) {
            const QChar ch = m_text[m_pos++];
            if (ch == u'"') {
                return true;
            }
            if (ch == u'\\') {
                if (atEnd()) {
                    return false;
                }
                const QChar esc = m_text[m_pos++];
                switch (esc.unicode()) {
                case u'n': out.append(u'\n'); break;
                case u'r': out.append(u'\r'); break;
                case u't': out.append(u'\t'); break;
                case u'\\': out.append(u'\\'); break;
                case u'"': out.append(u'"'); break;
                default: out.append(esc); break;
                }
            } else {
                out.append(ch);
            }
        }
        return false;
    }

    // Reads either `"string"` or `<tag>:"string"` (e.g. `resource:"..."`).
    bool readPossiblyTaggedString(QString& out)
    {
        skipWsAndComments();
        if (atEnd()) {
            return false;
        }
        if (m_text[m_pos] == u'"') {
            return readQuotedString(out);
        }
        const qsizetype saved = m_pos;
        while (!atEnd() && (m_text[m_pos].isLetterOrNumber() || m_text[m_pos] == u'_')) {
            ++m_pos;
        }
        if (!atEnd() && m_text[m_pos] == u':') {
            ++m_pos;
            return readQuotedString(out);
        }
        m_pos = saved;
        return false;
    }

    bool readIdentifier(QString& out)
    {
        skipWsAndComments();
        const qsizetype start = m_pos;
        while (!atEnd()) {
            const QChar ch = m_text[m_pos];
            if (ch.isLetterOrNumber() || ch == u'_' || ch == u'-' || ch == u'.' || ch == u'+') {
                ++m_pos;
            } else {
                break;
            }
        }
        if (m_pos == start) {
            return false;
        }
        out = m_text.mid(start, m_pos - start).toString();
        return true;
    }

    bool readKey(QString& out)
    {
        skipWsAndComments();
        if (atEnd()) {
            return false;
        }
        if (m_text[m_pos] == u'"') {
            return readQuotedString(out);
        }
        return readIdentifier(out);
    }

    bool readNumber(double& out)
    {
        QString token;
        if (!readIdentifier(token)) {
            return false;
        }
        bool ok = false;
        out = token.toDouble(&ok);
        return ok;
    }

    bool skipBinaryBlob() noexcept
    {
        // KV3 binary blobs are `#\[ hex bytes \]`
        if (!consumeChar(u'#') || !consumeChar(u'[')) {
            return false;
        }
        while (!atEnd() && m_text[m_pos] != u']') {
            ++m_pos;
        }
        if (atEnd()) {
            return false;
        }
        ++m_pos;
        return true;
    }

    bool skipValue(int depth)
    {
        if (depth > 64) {
            return false;
        }
        skipWsAndComments();
        if (atEnd()) {
            return false;
        }
        const QChar ch = m_text[m_pos];
        if (ch == u'{') {
            ++m_pos;
            while (true) {
                skipWsAndComments();
                if (consumeChar(u'}')) {
                    return true;
                }
                QString dummyKey;
                if (!readKey(dummyKey) || !consumeChar(u'=') || !skipValue(depth + 1)) {
                    return false;
                }
                skipWsAndComments();
                consumeChar(u',');
            }
        }
        if (ch == u'[') {
            ++m_pos;
            while (true) {
                skipWsAndComments();
                if (consumeChar(u']')) {
                    return true;
                }
                if (!skipValue(depth + 1)) {
                    return false;
                }
                skipWsAndComments();
                consumeChar(u',');
            }
        }
        if (ch == u'"') {
            QString dummy;
            return readQuotedString(dummy);
        }
        if (ch == u'#') {
            return skipBinaryBlob();
        }
        // Tagged string (e.g. `resource:"..."`) or scalar token (number, bool, null)
        QString token;
        if (!readIdentifier(token)) {
            return false;
        }
        if (!atEnd() && m_text[m_pos] == u':') {
            ++m_pos;
            return skipValue(depth + 1);
        }
        return true;
    }

    bool readStringArray(QVector<QString>& out)
    {
        if (!consumeChar(u'[')) {
            return false;
        }
        out.clear();
        while (true) {
            skipWsAndComments();
            if (consumeChar(u']')) {
                return true;
            }
            QString s;
            if (!readPossiblyTaggedString(s)) {
                return false;
            }
            out.push_back(std::move(s));
            skipWsAndComments();
            consumeChar(u',');
        }
    }

    bool readIntArray(QVector<int>& out)
    {
        if (!consumeChar(u'[')) {
            return false;
        }
        out.clear();
        while (true) {
            skipWsAndComments();
            if (consumeChar(u']')) {
                return true;
            }
            double v = 0.0;
            if (!readNumber(v)) {
                return false;
            }
            out.push_back(static_cast<int>(std::llround(v)));
            skipWsAndComments();
            consumeChar(u',');
        }
    }

    template <size_t N>
    bool readVecArray(QVector<std::array<float, N>>& out)
    {
        if (!consumeChar(u'[')) {
            return false;
        }
        out.clear();
        while (true) {
            skipWsAndComments();
            if (consumeChar(u']')) {
                return true;
            }
            if (!consumeChar(u'[')) {
                return false;
            }
            std::array<float, N> vec{};
            for (size_t i = 0; i < N; ++i) {
                double v = 0.0;
                if (!readNumber(v)) {
                    return false;
                }
                vec[i] = static_cast<float>(v);
                skipWsAndComments();
                consumeChar(u',');
            }
            if (!consumeChar(u']')) {
                return false;
            }
            out.push_back(vec);
            skipWsAndComments();
            consumeChar(u',');
        }
    }

    bool parseModelSkeleton()
    {
        if (!consumeChar(u'{')) {
            return false;
        }
        while (true) {
            skipWsAndComments();
            if (consumeChar(u'}')) {
                break;
            }
            QString key;
            if (!readKey(key) || !consumeChar(u'=')) {
                return false;
            }
            if (key == QLatin1String("m_boneName")) {
                if (!readStringArray(m_data.boneNames)) return false;
            } else if (key == QLatin1String("m_nParent")) {
                if (!readIntArray(m_data.parents)) return false;
            } else if (key == QLatin1String("m_nFlag")) {
                if (!readIntArray(m_data.flags)) return false;
            } else if (key == QLatin1String("m_bonePosParent")) {
                if (!readVecArray<3>(m_data.positions)) return false;
            } else if (key == QLatin1String("m_boneRotParent")) {
                if (!readVecArray<4>(m_data.rotations)) return false;
            } else {
                if (!skipValue(1)) return false;
            }
            skipWsAndComments();
            consumeChar(u',');
        }
        m_foundSkeleton = true;
        return true;
    }

    bool parseAnimGraph2Refs()
    {
        if (!consumeChar(u'[')) {
            return false;
        }
        m_data.animGraphs.clear();
        while (true) {
            skipWsAndComments();
            if (consumeChar(u']')) {
                return true;
            }
            if (!consumeChar(u'{')) {
                return false;
            }
            ModelAnimGraph2Binding binding;
            while (true) {
                skipWsAndComments();
                if (consumeChar(u'}')) {
                    break;
                }
                QString key;
                if (!readKey(key) || !consumeChar(u'=')) {
                    return false;
                }
                if (key == QLatin1String("m_sIdentifier")) {
                    if (!readPossiblyTaggedString(binding.identifier)) return false;
                } else if (key == QLatin1String("m_hGraph")) {
                    if (!readPossiblyTaggedString(binding.graphPath)) return false;
                } else {
                    if (!skipValue(2)) return false;
                }
                skipWsAndComments();
                consumeChar(u',');
            }
            if (!binding.graphPath.isEmpty()) {
                m_data.animGraphs.push_back(std::move(binding));
            }
            skipWsAndComments();
            consumeChar(u',');
        }
    }

    QStringView m_text;
    qsizetype m_pos = 0;
    bool m_foundSkeleton = false;
    RawParsedData m_data;
};

} // namespace

// ============================================================================
// Canonical 86 Bones & Official Constraints / AnimGraph2 / NmSkeleton
// ============================================================================

const QStringList& Cs2CharacterSkeletonLoader::canonicalBoneNames()
{
    static const QStringList kNames = {
        QStringLiteral("root_motion"),
        QStringLiteral("pelvis"),
        QStringLiteral("spine_0"),
        QStringLiteral("spine_1"),
        QStringLiteral("spine_2"),
        QStringLiteral("spine_3"),
        QStringLiteral("neck_0"),
        QStringLiteral("head_0"),
        QStringLiteral("clavicle_L"),
        QStringLiteral("arm_upper_L"),
        QStringLiteral("arm_lower_L"),
        QStringLiteral("hand_L"),
        QStringLiteral("clavicle_R"),
        QStringLiteral("arm_upper_R"),
        QStringLiteral("arm_lower_R"),
        QStringLiteral("hand_R"),
        QStringLiteral("jiggle_primary"),
        QStringLiteral("leg_upper_L"),
        QStringLiteral("leg_lower_L"),
        QStringLiteral("ankle_L"),
        QStringLiteral("leg_upper_R"),
        QStringLiteral("leg_lower_R"),
        QStringLiteral("ankle_R"),
        QStringLiteral("wpnPivot"),
        QStringLiteral("wpn"),
        QStringLiteral("eyeball_l"),
        QStringLiteral("eyeball_r"),
        QStringLiteral("eye_target"),
        QStringLiteral("finger_middle_meta_L"),
        QStringLiteral("finger_middle_0_L"),
        QStringLiteral("finger_middle_1_L"),
        QStringLiteral("finger_middle_2_L"),
        QStringLiteral("finger_pinky_meta_L"),
        QStringLiteral("finger_pinky_0_L"),
        QStringLiteral("finger_pinky_1_L"),
        QStringLiteral("finger_pinky_2_L"),
        QStringLiteral("finger_index_meta_L"),
        QStringLiteral("finger_index_0_L"),
        QStringLiteral("finger_index_1_L"),
        QStringLiteral("finger_index_2_L"),
        QStringLiteral("finger_thumb_0_L"),
        QStringLiteral("finger_thumb_1_L"),
        QStringLiteral("finger_thumb_2_L"),
        QStringLiteral("finger_ring_meta_L"),
        QStringLiteral("finger_ring_0_L"),
        QStringLiteral("finger_ring_1_L"),
        QStringLiteral("finger_ring_2_L"),
        QStringLiteral("arm_lower_L_TWIST"),
        QStringLiteral("arm_lower_L_TWIST1"),
        QStringLiteral("arm_upper_L_TWIST"),
        QStringLiteral("arm_upper_L_TWIST1"),
        QStringLiteral("finger_middle_meta_R"),
        QStringLiteral("finger_middle_0_R"),
        QStringLiteral("finger_middle_1_R"),
        QStringLiteral("finger_middle_2_R"),
        QStringLiteral("finger_pinky_meta_R"),
        QStringLiteral("finger_pinky_0_R"),
        QStringLiteral("finger_pinky_1_R"),
        QStringLiteral("finger_pinky_2_R"),
        QStringLiteral("finger_index_meta_R"),
        QStringLiteral("finger_index_0_R"),
        QStringLiteral("finger_index_1_R"),
        QStringLiteral("finger_index_2_R"),
        QStringLiteral("finger_thumb_0_R"),
        QStringLiteral("finger_thumb_1_R"),
        QStringLiteral("finger_thumb_2_R"),
        QStringLiteral("finger_ring_meta_R"),
        QStringLiteral("finger_ring_0_R"),
        QStringLiteral("finger_ring_1_R"),
        QStringLiteral("finger_ring_2_R"),
        QStringLiteral("arm_lower_R_TWIST"),
        QStringLiteral("arm_lower_R_TWIST1"),
        QStringLiteral("arm_upper_R_TWIST"),
        QStringLiteral("arm_upper_R_TWIST1"),
        QStringLiteral("ball_L"),
        QStringLiteral("leg_upper_L_TWIST"),
        QStringLiteral("leg_upper_L_TWIST1"),
        QStringLiteral("ball_R"),
        QStringLiteral("leg_upper_R_TWIST"),
        QStringLiteral("leg_upper_R_TWIST1"),
        QStringLiteral("head_0_TWIST"),
        QStringLiteral("scapula_L"),
        QStringLiteral("scapula_R"),
        QStringLiteral("scap_AIMUP"),
        QStringLiteral("scap_R_AIMAT"),
        QStringLiteral("scap_L_AIMAT"),
    };
    return kNames;
}

QVector<ModelBoneConstraint> Cs2CharacterSkeletonLoader::officialConstraints()
{
    QVector<ModelBoneConstraint> list;
    list.reserve(16);

    auto addTiltTwist = [&](const QString& name, const QString& slave, const QString& target, float weight) {
        ModelBoneConstraint c;
        c.kind = ModelBoneConstraintKind::TiltTwist;
        c.name = name;
        c.constrainedBone = slave;
        c.parentBone = target;
        c.weight = weight;
        c.tiltAxis = 0;
        c.twistAxis = 0;
        list.push_back(std::move(c));
    };

    // Head twist + midpoint constraint
    addTiltTwist(QStringLiteral("cs2_twist_head_0"), QStringLiteral("head_0_TWIST"), QStringLiteral("head_0"), 0.5f);
    {
        ModelBoneConstraint pt;
        pt.kind = ModelBoneConstraintKind::Point;
        pt.name = QStringLiteral("cs2_point_head_0_twist");
        pt.constrainedBone = QStringLiteral("head_0_TWIST");
        pt.parentBone = QStringLiteral("neck_0");
        pt.weight = 0.5f;
        pt.secondaryParentBone = QStringLiteral("head_0");
        pt.secondaryWeight = 0.5f;
        list.push_back(std::move(pt));
    }

    // Forearm twist (L/R)
    addTiltTwist(QStringLiteral("cs2_twist_arm_lower_L"), QStringLiteral("arm_lower_L_TWIST"), QStringLiteral("hand_L"), 0.5f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_lower_L1"), QStringLiteral("arm_lower_L_TWIST1"), QStringLiteral("hand_L"), 1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_lower_R"), QStringLiteral("arm_lower_R_TWIST"), QStringLiteral("hand_R"), 0.5f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_lower_R1"), QStringLiteral("arm_lower_R_TWIST1"), QStringLiteral("hand_R"), 1.0f);

    // Upper arm twist (L/R)
    addTiltTwist(QStringLiteral("cs2_twist_arm_upper_L"), QStringLiteral("arm_upper_L_TWIST"), QStringLiteral("arm_upper_L"), -1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_upper_L1"), QStringLiteral("arm_upper_L_TWIST1"), QStringLiteral("arm_upper_L"), -0.5f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_upper_R"), QStringLiteral("arm_upper_R_TWIST"), QStringLiteral("arm_upper_R"), -1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_arm_upper_R1"), QStringLiteral("arm_upper_R_TWIST1"), QStringLiteral("arm_upper_R"), -0.5f);

    // Upper leg twist (L/R)
    addTiltTwist(QStringLiteral("cs2_twist_leg_upper_L"), QStringLiteral("leg_upper_L_TWIST"), QStringLiteral("leg_upper_L"), -1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_leg_upper_L1"), QStringLiteral("leg_upper_L_TWIST1"), QStringLiteral("leg_upper_L"), -0.5f);
    addTiltTwist(QStringLiteral("cs2_twist_leg_upper_R"), QStringLiteral("leg_upper_R_TWIST"), QStringLiteral("leg_upper_R"), -1.0f);
    addTiltTwist(QStringLiteral("cs2_twist_leg_upper_R1"), QStringLiteral("leg_upper_R_TWIST1"), QStringLiteral("leg_upper_R"), -0.5f);

    // Scapula aim constraints (L/R)
    {
        ModelBoneConstraint aimL;
        aimL.kind = ModelBoneConstraintKind::Aim;
        aimL.name = QStringLiteral("cs2_aim_scapula_L");
        aimL.constrainedBone = QStringLiteral("scapula_L");
        aimL.parentBone = QStringLiteral("scap_L_AIMAT");
        aimL.secondaryParentBone = QStringLiteral("scap_AIMUP");
        aimL.weight = 1.0f;
        aimL.aimUpVector = {0.0f, 0.0f, 1.0f};
        aimL.aimForwardVector = {1.0f, 0.0f, 0.0f};
        list.push_back(std::move(aimL));
    }
    {
        ModelBoneConstraint aimR;
        aimR.kind = ModelBoneConstraintKind::Aim;
        aimR.name = QStringLiteral("cs2_aim_scapula_R");
        aimR.constrainedBone = QStringLiteral("scapula_R");
        aimR.parentBone = QStringLiteral("scap_R_AIMAT");
        aimR.secondaryParentBone = QStringLiteral("scap_AIMUP");
        aimR.weight = 1.0f;
        aimR.aimUpVector = {0.0f, 0.0f, -1.0f};
        aimR.aimForwardVector = {1.0f, 0.0f, 0.0f};
        list.push_back(std::move(aimR));
    }

    return list;
}

QVector<ModelAnimGraph2Binding> Cs2CharacterSkeletonLoader::officialAnimGraphs()
{
    return {
        {QStringLiteral(""), QStringLiteral("animation/graphs/worldmodel/worldmodel.vnmgraph")},
        {QStringLiteral("worldmodel"), QStringLiteral("animation/graphs/worldmodel/worldmodel.vnmgraph")},
        {QStringLiteral("uimodel"), QStringLiteral("animation/graphs/ui/uimodel.vnmgraph")},
        {QStringLiteral("hudmodel"), QStringLiteral("animation/graphs/viewmodel/viewmodel.vnmgraph")},
    };
}

QVector<ModelNmSkeletonBinding> Cs2CharacterSkeletonLoader::officialNmSkeletons()
{
    return {
        {QStringLiteral("animation/skeletons/characters/worldmodel.vnmskel"), false},
    };
}

// ============================================================================
// Public Loader Entry Points
// ============================================================================

Core::Result<Cs2OfficialSkeleton> Cs2CharacterSkeletonLoader::parseKv3DataText(
    QStringView kv3Text,
    const QString& sourceLabel)
{
    if (kv3Text.trimmed().isEmpty()) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "resourceinfo KV3 DATA output is empty."),
            sourceLabel);
    }

    Kv3TextSkeletonParser parser(kv3Text);
    auto parsedRes = parser.parse();
    if (!parsedRes.isSuccess()) {
        return Core::Result<Cs2OfficialSkeleton>::failure(parsedRes.error());
    }

    const RawParsedData& raw = parsedRes.value();
    const qsizetype rawCount = raw.boneNames.size();
    if (raw.parents.size() != rawCount ||
        raw.positions.size() != rawCount ||
        raw.rotations.size() != rawCount) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::CorruptedData,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "Inconsistent bone array lengths in CS2 m_modelSkeleton."),
            sourceLabel);
    }

    // Index raw bones by exact name (and lowercase fallback)
    QHash<QString, int> exactToRaw;
    QHash<QString, int> lowerToRaw;
    exactToRaw.reserve(rawCount);
    lowerToRaw.reserve(rawCount);
    for (int i = 0; i < rawCount; ++i) {
        exactToRaw.insert(raw.boneNames[i], i);
        lowerToRaw.insert(raw.boneNames[i].toLower(), i);
    }

    // Build canonical 86-bone list in exact canonical topological order
    const QStringList& canonical = canonicalBoneNames();
    QHash<int, int> rawToCanonical;
    rawToCanonical.reserve(canonical.size());

    QVector<int> canonicalToRaw;
    canonicalToRaw.reserve(canonical.size());

    for (int cIdx = 0; cIdx < canonical.size(); ++cIdx) {
        const QString& cname = canonical[cIdx];
        int rIdx = -1;
        if (const auto it = exactToRaw.constFind(cname); it != exactToRaw.constEnd()) {
            rIdx = it.value();
        } else if (const auto lit = lowerToRaw.constFind(cname.toLower()); lit != lowerToRaw.constEnd()) {
            rIdx = lit.value();
        } else {
            return Core::Result<Cs2OfficialSkeleton>::failure(
                Core::Error::ErrorCode::InvalidFile,
                QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 agent skeleton is missing canonical bone '%1'.").arg(cname),
                sourceLabel);
        }
        rawToCanonical.insert(rIdx, cIdx);
        canonicalToRaw.push_back(rIdx);
    }

    Cs2OfficialSkeleton out;
    out.sourceVmdlPath = sourceLabel;
    out.bones.reserve(canonical.size());

    for (int cIdx = 0; cIdx < canonical.size(); ++cIdx) {
        const int rIdx = canonicalToRaw[cIdx];
        int parentCanonical = -1;
        int walk = raw.parents[rIdx];
        int safety = 0;
        while (walk >= 0 && walk < rawCount && safety < rawCount) {
            auto pIt = rawToCanonical.constFind(walk);
            if (pIt != rawToCanonical.constEnd()) {
                parentCanonical = pIt.value();
                break;
            }
            walk = raw.parents[walk];
            ++safety;
        }

        ModelBone bone;
        bone.name = canonical[cIdx];
        bone.parentIndex = parentCanonical;
        bone.pos = raw.positions[rIdx];
        bone.quat = raw.rotations[rIdx];
        bone.flags = (rIdx < raw.flags.size()) ? raw.flags[rIdx] : 0;
        bone.doNotDiscard = true;
        bone.isOfficialCs2Bone = true;
        out.bones.push_back(std::move(bone));
    }

    computeBoneDerivedFields(out.bones);
    out.constraints = officialConstraints();
    out.animGraphs = raw.animGraphs.isEmpty() ? officialAnimGraphs() : raw.animGraphs;

    for (const QString& skelPath : raw.nmSkeletonPaths) {
        if (skelPath.contains(QLatin1String("worldmodel"), Qt::CaseInsensitive)) {
            out.nmSkeletons.push_back({skelPath, false});
            break;
        }
    }
    if (out.nmSkeletons.isEmpty()) {
        out.nmSkeletons = officialNmSkeletons();
    }

    return Core::Result<Cs2OfficialSkeleton>::success(std::move(out));
}

Core::Result<Cs2OfficialSkeleton> Cs2CharacterSkeletonLoader::loadFromCs2BaseDir(
    const Core::Path::FilesystemPath& cs2BaseDir,
    const Core::Async::CancellationToken& token,
    Core::Logging::TaskLoggingContext* taskCtx)
{
    if (token.isCancelled()) {
        return Core::Result<Cs2OfficialSkeleton>::cancelled();
    }
    if (cs2BaseDir.isEmpty()) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::InvalidPath,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 installation directory path is empty."));
    }

    const Core::Path::FilesystemPath resourceInfoExe = Domain::Tool::Cs2PathLayout::resourceInfoExecutable(cs2BaseDir);
    if (!resourceInfoExe.exists()) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 resourceinfo.exe was not found in the CS2 installation directory."),
            resourceInfoExe.toString());
    }

    const Core::Path::FilesystemPath cs2GameDir = Domain::Tool::Cs2PathLayout::gameDirectory(cs2BaseDir);
    if (!cs2GameDir.exists()) {
        return Core::Result<Cs2OfficialSkeleton>::failure(
            Core::Error::ErrorCode::FileNotFound,
            QCoreApplication::translate("Cs2CharacterSkeletonLoader", "CS2 game/csgo directory was not found."),
            cs2GameDir.toString());
    }

    static const QStringList kCandidateEntries = {
        QStringLiteral("agents/models/tm_phoenix/tm_phoenix.vmdl_c"),
        QStringLiteral("agents/models/ctm_diver/ctm_diver_varianta.vmdl_c"),
        QStringLiteral("agents/models/ctm_diver_varianta/ctm_diver_varianta.vmdl_c"),
        QStringLiteral("agents/models/ctm_sas/ctm_sas.vmdl_c"),
        QStringLiteral("agents/models/ctm_fbi/ctm_fbi.vmdl_c"),
    };

    QString lastFailureDetails;
    for (const QString& entry : kCandidateEntries) {
        if (token.isCancelled()) {
            return Core::Result<Cs2OfficialSkeleton>::cancelled();
        }

        const QStringList args = {
            QStringLiteral("-game"),
            QDir::toNativeSeparators(cs2GameDir.toString()),
            QStringLiteral("-i"),
            entry,
            QStringLiteral("-b"),
            QStringLiteral("DATA"),
            QStringLiteral("-baremode"),
        };

        std::shared_ptr<Core::Logging::TaskLoggingContext> childTask;
        if (taskCtx != nullptr) {
            const QString cmdLine = QStringLiteral("%1 %2").arg(resourceInfoExe.toString(), args.join(QLatin1Char(' ')));
            childTask = taskCtx->createToolSubTask(cmdLine);
        }

        Core::Process::ProcessOptions procOptions;
        procOptions.arguments = args;
        procOptions.workingDirectory = cs2GameDir.toString();
        procOptions.timeout = 15000;
        procOptions.cancellationToken = token;
        if (childTask) {
            procOptions.onStdErrLine = [childTask](const QString& line) {
                childTask->logExternalToolOutput(line, Core::Logging::LogLevel::Warning);
            };
        }

        const auto procResult = Core::Process::ProcessRunner::run(resourceInfoExe.toString(), args, procOptions);
        if (procResult.isCancelled() || token.isCancelled()) {
            if (childTask) {
                childTask->cancelToolSubTask(
                    QCoreApplication::translate("Cs2CharacterSkeletonLoader", "resourceinfo cancelled"));
            }
            return Core::Result<Cs2OfficialSkeleton>::cancelled();
        }

        if (!procResult.isSuccess()) {
            lastFailureDetails = procResult.toError().details();
            if (lastFailureDetails.isEmpty()) {
                lastFailureDetails = procResult.errorMessage;
            }
            if (childTask) {
                childTask->failToolSubTask(lastFailureDetails);
            }
            continue;
        }

        auto parseRes = parseKv3DataText(procResult.stdOut, entry);
        if (parseRes.isSuccess()) {
            if (childTask) {
                childTask->info(QStringLiteral("Extracted %1 canonical CS2 bones from %2")
                                    .arg(parseRes.value().bones.size())
                                    .arg(entry));
                childTask->finishToolSubTask(QStringLiteral("Loaded CS2 official skeleton"));
            }
            return parseRes;
        }

        lastFailureDetails = parseRes.details().isEmpty() ? parseRes.message() : parseRes.details();
        if (childTask) {
            childTask->failToolSubTask(lastFailureDetails);
        }
    }

    return Core::Result<Cs2OfficialSkeleton>::failure(
        Core::Error::ErrorCode::EntryNotFound,
        QCoreApplication::translate(
            "Cs2CharacterSkeletonLoader",
            "Could not load an official CS2 character agent skeleton via resourceinfo.exe."),
        lastFailureDetails.isEmpty() ? cs2BaseDir.toString() : lastFailureDetails);
}

} // namespace Domain::Model
