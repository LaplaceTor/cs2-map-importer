#include "Domain/Model/ModelVmdlWriter.h"

#include <QCoreApplication>
#include <QMap>
#include <QSet>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <string_view>

#include "Core/Error/Error.h"
#include "Core/Error/ErrorCode.h"
#include "Core/Error/ExecutionGuard.h"
#include "Core/FileSystem/AtomicFile.h"
#include "Domain/Asset/AssetLocateStrategy.h"
#include "Domain/Model/ModelFbxWriter.h"

namespace Domain::Model {
namespace {

constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;

QString indentStr(int level) {
    return QString(level, u'\t');
}

QString formatFloat(double v) {
    if (!std::isfinite(v) || v == 0.0) {
        return QStringLiteral("0.0");
    }

    char buf[64];
    const auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), v, std::chars_format::fixed, 6);
    if (ec == std::errc{}) {
        std::string_view sv(buf, static_cast<std::size_t>(ptr - buf));
        if (sv.find('.') != std::string_view::npos) {
            while (sv.size() > 1 && sv.back() == '0') {
                sv.remove_suffix(1);
            }
            if (!sv.empty() && sv.back() == '.') {
                // Keep ".0" so KV3 parses as float rather than integer
                std::string s(sv);
                s.push_back('0');
                if (s == "-0.0") {
                    return QStringLiteral("0.0");
                }
                return QString::fromLatin1(s.data(), static_cast<qsizetype>(s.size()));
            }
        }
        if (sv == "-0" || sv == "-0.0") {
            return QStringLiteral("0.0");
        }
        return QString::fromLatin1(sv.data(), static_cast<qsizetype>(sv.size()));
    }

    return QString::number(v, 'f', 6);
}

QString formatVec3(const std::array<float, 3>& v) {
    return QStringLiteral("[ %1, %2, %3 ]")
        .arg(formatFloat(v[0]), formatFloat(v[1]), formatFloat(v[2]));
}

QString formatBool(bool v) {
    return v ? QStringLiteral("true") : QStringLiteral("false");
}

QString escapeKv3(const QString& s) {
    QString out;
    out.reserve(s.size() + 8);
    for (const QChar ch : s) {
        if (ch == u'\\') {
            out += QStringLiteral("\\\\");
        } else if (ch == u'"') {
            out += QStringLiteral("\\\"");
        } else if (ch == u'\n') {
            out += QStringLiteral("\\n");
        } else if (ch == u'\r') {
            out += QStringLiteral("\\r");
        } else if (ch == u'\t') {
            out += QStringLiteral("\\t");
        } else {
            out += ch;
        }
    }
    return out;
}

QString normalizeRelPath(const QString& p) {
    return Domain::Asset::AssetLocateStrategy::normalizeRelativePath(p);
}

QString sanitizeNodeName(const QString& raw, const QString& fallback) {
    QString out;
    out.reserve(raw.size());
    for (const QChar ch : raw) {
        if (ch.isLetterOrNumber() || ch == u'_') {
            out += ch;
        } else {
            out += u'_';
        }
    }
    while (out.startsWith(u'_') && out.size() > 1) {
        out.remove(0, 1);
    }
    while (out.endsWith(u'_') && out.size() > 1) {
        out.chop(1);
    }
    if (out.isEmpty() || out == QStringLiteral("_")) {
        return fallback;
    }
    return out;
}

std::array<float, 3> quatToQAngleDeg(const std::array<float, 4>& q) {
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

    const double m00 = 1.0 - 2.0 * (yy + zz);
    const double m10 = 2.0 * (xy + wz);
    const double m11 = 1.0 - 2.0 * (xx + zz);
    const double m12 = 2.0 * (yz - wx);
    const double m20 = 2.0 * (xz - wy);
    const double m21 = 2.0 * (yz + wx);
    const double m22 = 1.0 - 2.0 * (xx + yy);

    const double pitch = std::asin(std::clamp(-m20, -1.0, 1.0));
    double roll = 0.0;
    double yaw = 0.0;
    if (std::abs(m20) < 0.999999) {
        roll = std::atan2(m21, m22);
        yaw = std::atan2(m10, m00);
    } else {
        roll = std::atan2(-m12, m11);
        yaw = 0.0;
    }

    // Source QAngle order: [pitch (Y), yaw (Z), roll (X)] in degrees
    return {
        static_cast<float>(pitch * kRadToDeg),
        static_cast<float>(yaw * kRadToDeg),
        static_cast<float>(roll * kRadToDeg),
    };
}

// ============================================================================
// Lightweight Source 1 $keyvalues Parser (for prop_data and break blocks)
// ============================================================================

struct S1KvNode {
    QString key;
    QString value;
    bool isBlock = false;
    QVector<S1KvNode> children;
};

QVector<S1KvNode> parseS1KeyValues(const QString& text) {
    QVector<QString> tokens;
    const qsizetype n = text.size();
    qsizetype i = 0;
    while (i < n) {
        const QChar c = text[i];
        if (c.isSpace()) {
            ++i;
            continue;
        }
        if (c == u'/' && i + 1 < n && text[i + 1] == u'/') {
            while (i < n && text[i] != u'\n') {
                ++i;
            }
            continue;
        }
        if (c == u'{' || c == u'}') {
            tokens.push_back(QString(c));
            ++i;
            continue;
        }
        if (c == u'"') {
            ++i;
            QString tok;
            while (i < n && text[i] != u'"') {
                if (text[i] == u'\\' && i + 1 < n) {
                    ++i;
                }
                tok += text[i++];
            }
            if (i < n && text[i] == u'"') {
                ++i;
            }
            tokens.push_back(tok);
            continue;
        }
        QString tok;
        while (i < n && !text[i].isSpace() && text[i] != u'{' && text[i] != u'}' && text[i] != u'"') {
            tok += text[i++];
        }
        tokens.push_back(tok);
    }

    qsizetype pos = 0;
    auto parseBlock = [&](auto& self) -> QVector<S1KvNode> {
        QVector<S1KvNode> list;
        while (pos < tokens.size()) {
            if (tokens[pos] == QStringLiteral("}")) {
                ++pos;
                break;
            }
            const QString key = tokens[pos++];
            if (pos >= tokens.size()) {
                break;
            }
            if (tokens[pos] == QStringLiteral("{")) {
                ++pos;
                S1KvNode node;
                node.key = key;
                node.isBlock = true;
                node.children = self(self);
                list.push_back(std::move(node));
            } else if (tokens[pos] != QStringLiteral("}")) {
                S1KvNode node;
                node.key = key;
                node.value = tokens[pos++];
                node.isBlock = false;
                list.push_back(std::move(node));
            }
        }
        return list;
    };

    return parseBlock(parseBlock);
}

const S1KvNode* findKvBlock(const QVector<S1KvNode>& nodes, const QString& nameLower) {
    for (const auto& node : nodes) {
        if (node.isBlock) {
            if (node.key.compare(nameLower, Qt::CaseInsensitive) == 0) {
                return &node;
            }
            if (const S1KvNode* nested = findKvBlock(node.children, nameLower)) {
                return nested;
            }
        }
    }
    return nullptr;
}

// ============================================================================
// KV3 Section Writers
// ============================================================================

void writeRemaps(QString& out, int ind, const QVector<VmdlMaterialRemap>& remaps) {
    if (remaps.isEmpty()) {
        out += QStringLiteral("[  ]\n");
        return;
    }
    out += QStringLiteral("\n%1[\n").arg(indentStr(ind));
    for (const auto& r : remaps) {
        out += QStringLiteral("%1{\n%2from = \"%3\"\n%2to = \"%4\"\n%1},\n")
                   .arg(indentStr(ind + 1), indentStr(ind + 2), escapeKv3(r.from), escapeKv3(normalizeRelPath(r.to)));
    }
    out += QStringLiteral("%1]\n").arg(indentStr(ind));
}

void writeMaterialGroupList(QString& out, const VmdlWriteRequest& req) {
    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"MaterialGroupList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");

    const QString globalDefault = normalizeRelPath(req.globalDefaultMaterial);
    out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"DefaultMaterialGroup\"\n\t\t\t\t\t\tremaps = ");
    writeRemaps(out, 6, req.defaultMaterialRemaps);
    out += QStringLiteral("\t\t\t\t\t\tuse_global_default = %1\n").arg(formatBool(!globalDefault.isEmpty()));
    out += QStringLiteral("\t\t\t\t\t\tglobal_default_material = \"%1\"\n").arg(escapeKv3(globalDefault));
    out += QStringLiteral("\t\t\t\t\t},\n");

    for (const auto& grp : req.extraMaterialGroups) {
        out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"MaterialGroup\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(grp.name));
        out += QStringLiteral("\t\t\t\t\t\tremaps = ");
        writeRemaps(out, 6, grp.remaps);
        out += QStringLiteral("\t\t\t\t\t},\n");
    }

    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeRenderMeshList(QString& out, const VmdlWriteRequest& req) {
    if (req.renderMeshes.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"RenderMeshList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (const auto& rm : req.renderMeshes) {
        out += QStringLiteral("\t\t\t\t\t{\n");
        out += QStringLiteral("\t\t\t\t\t\t_class = \"RenderMeshFile\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(rm.name));
        out += QStringLiteral("\t\t\t\t\t\tfilename = \"%1\"\n").arg(escapeKv3(normalizeRelPath(rm.relativeFbxPath)));
        out += QStringLiteral("\t\t\t\t\t\timport_scale = 1.0\n");
        out += QStringLiteral("\t\t\t\t\t\timport_filter = \n\t\t\t\t\t\t{\n");
        out += QStringLiteral("\t\t\t\t\t\t\texclude_by_default = false\n");
        out += QStringLiteral("\t\t\t\t\t\t\texception_list = [  ]\n");
        out += QStringLiteral("\t\t\t\t\t\t}\n");

        if (req.config.highPrecisionTangentsAndUvs) {
            out += QStringLiteral("\t\t\t\t\t\tchildren = \n\t\t\t\t\t\t[\n");
            out += QStringLiteral("\t\t\t\t\t\t\t{\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\t_class = \"RenderMeshMarkup\"\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tmaterial_search_path = \"\"\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tuse_expensive_tangents = true\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\thigh_precision_texcoords = true\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\thigh_precision_blendweights = false\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tcalc_per_vertex_curvature = false\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tprefer_high_density_tris_in_uv_density_calc = false\n");
            out += QStringLiteral("\t\t\t\t\t\t\t},\n");
            out += QStringLiteral("\t\t\t\t\t\t]\n");
        }
        out += QStringLiteral("\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeBodyGroupList(QString& out, const ModelAsset& asset, const VmdlWriteRequest& req) {
    bool hasMultiChoices = asset.bodyParts.size() > 1;
    if (!hasMultiChoices) {
        for (const auto& bp : asset.bodyParts) {
            if (bp.subModels.size() > 1) {
                hasMultiChoices = true;
                break;
            }
        }
    }
    if (!hasMultiChoices) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"BodyGroupList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (int bpIdx = 0; bpIdx < asset.bodyParts.size(); ++bpIdx) {
        const auto& bp = asset.bodyParts[bpIdx];
        const QString bpName = sanitizeNodeName(bp.name, QStringLiteral("body_%1").arg(bpIdx));
        out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"BodyGroup\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(bpName));
        out += QStringLiteral("\t\t\t\t\t\thidden_in_tools = false\n");
        out += QStringLiteral("\t\t\t\t\t\tchildren = \n\t\t\t\t\t\t[\n");

        QSet<QString> usedChoiceNames;
        for (int smIdx = 0; smIdx < bp.subModels.size(); ++smIdx) {
            const auto& sm = bp.subModels[smIdx];
            QStringList meshNames;
            if (!sm.isBlank) {
                for (const auto& rm : req.renderMeshes) {
                    if (rm.bodyPartIndex == bpIdx && rm.subModelIndex == smIdx) {
                        meshNames.push_back(rm.name);
                    }
                }
            }
            const QString rawChoice = sm.isBlank
                ? QStringLiteral("blank")
                : (sm.name.isEmpty() ? QStringLiteral("choice_%1").arg(smIdx) : sm.name);
            QString choiceName = sanitizeNodeName(rawChoice, QStringLiteral("choice_%1").arg(smIdx));
            if (choiceName.size() > 48) {
                choiceName = choiceName.right(48);
            }
            if (usedChoiceNames.contains(choiceName.toLower())) {
                choiceName = QStringLiteral("%1_%2").arg(choiceName).arg(smIdx);
            }
            usedChoiceNames.insert(choiceName.toLower());

            out += QStringLiteral("\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\t_class = \"BodyGroupChoice\"\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(choiceName));
            if (meshNames.isEmpty()) {
                out += QStringLiteral("\t\t\t\t\t\t\t\tmeshes = [  ]\n");
            } else {
                out += QStringLiteral("\t\t\t\t\t\t\t\tmeshes = \n\t\t\t\t\t\t\t\t[\n");
                for (const auto& mn : meshNames) {
                    out += QStringLiteral("\t\t\t\t\t\t\t\t\t\"%1\",\n").arg(escapeKv3(mn));
                }
                out += QStringLiteral("\t\t\t\t\t\t\t\t]\n");
            }
            out += QStringLiteral("\t\t\t\t\t\t\t},\n");
        }

        out += QStringLiteral("\t\t\t\t\t\t]\n\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeLodGroupList(QString& out, const VmdlWriteRequest& req) {
    struct LodBucket {
        float switchThreshold = 0.0f;
        QStringList meshes;
    };
    QMap<int, LodBucket> buckets;
    for (const auto& rm : req.renderMeshes) {
        auto& b = buckets[rm.lodIndex];
        if (b.meshes.isEmpty()) {
            b.switchThreshold = (rm.lodIndex == 0) ? 0.0f : rm.switchThreshold;
        }
        b.meshes.push_back(rm.name);
    }
    if (buckets.size() <= 1) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"LODGroupList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (auto it = buckets.constBegin(); it != buckets.constEnd(); ++it) {
        out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"LODGroup\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"LOD%1\"\n").arg(it.key());
        out += QStringLiteral("\t\t\t\t\t\tswitch_threshold = %1\n").arg(formatFloat(it.value().switchThreshold));
        out += QStringLiteral("\t\t\t\t\t\tmeshes = \n\t\t\t\t\t\t[\n");
        for (const auto& mn : it.value().meshes) {
            out += QStringLiteral("\t\t\t\t\t\t\t\"%1\",\n").arg(escapeKv3(mn));
        }
        out += QStringLiteral("\t\t\t\t\t\t]\n\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writePhysicsShapeAndBodyLists(QString& out, const ModelAsset& asset, const VmdlWriteRequest& req) {
    if (!req.config.importPhysics || req.physicsFbxPath.isEmpty() || asset.physics.isEmpty()) {
        return;
    }

    const QString physPath = normalizeRelPath(req.physicsFbxPath);
    const QString defaultSurface = asset.surfaceProp.isEmpty() ? QStringLiteral("default") : asset.surfaceProp;

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"PhysicsShapeList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");

    if (asset.physics.solids.size() == 1) {
        const auto& solid = asset.physics.solids[0];
        const QString surf = solid.surfaceProp.isEmpty() ? defaultSurface : solid.surfaceProp;
        const QString nodeName = sanitizeNodeName(solid.name, QStringLiteral("physics_hull"));
        const QString parentBone = asset.isStaticProp ? QString() : solid.parentBoneName;

        out += QStringLiteral("\t\t\t\t\t{\n");
        out += QStringLiteral("\t\t\t\t\t\t_class = \"PhysicsHullFile\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(nodeName));
        out += QStringLiteral("\t\t\t\t\t\tparent_bone = \"%1\"\n").arg(escapeKv3(parentBone));
        out += QStringLiteral("\t\t\t\t\t\tsurface_prop = \"%1\"\n").arg(escapeKv3(surf));
        out += QStringLiteral("\t\t\t\t\t\tcollision_prop = \"default\"\n");
        out += QStringLiteral("\t\t\t\t\t\trecenter_on_parent_bone = false\n");
        out += QStringLiteral("\t\t\t\t\t\toffset_origin = [ 0.0, 0.0, 0.0 ]\n");
        out += QStringLiteral("\t\t\t\t\t\toffset_angles = [ 0.0, 0.0, 0.0 ]\n");
        out += QStringLiteral("\t\t\t\t\t\tfilename = \"%1\"\n").arg(escapeKv3(physPath));
        out += QStringLiteral("\t\t\t\t\t\timport_scale = 1.0\n");
        out += QStringLiteral("\t\t\t\t\t\tfaceMergeAngle = 10.0\n");
        out += QStringLiteral("\t\t\t\t\t\tmaxHullVertices = 0\n");
        out += QStringLiteral("\t\t\t\t\t\timport_mode = \"HullPerMesh\"\n");
        out += QStringLiteral("\t\t\t\t\t\tsmall_element_threshold = 0.0\n");
        out += QStringLiteral("\t\t\t\t\t\tthin_element_threshold = 0.0\n");
        out += QStringLiteral("\t\t\t\t\t\toptimization_algorithm = \"QEM\"\n");
        out += QStringLiteral("\t\t\t\t\t\timport_filter = \n\t\t\t\t\t\t{\n");
        out += QStringLiteral("\t\t\t\t\t\t\texclude_by_default = false\n");
        out += QStringLiteral("\t\t\t\t\t\t\texception_list = [  ]\n");
        out += QStringLiteral("\t\t\t\t\t\t}\n");
        out += QStringLiteral("\t\t\t\t\t},\n");
    } else {
        // Multi-solid ragdoll: 1 PhysicsHullFile per solid using exact Geometry names in exception_list
        for (int si = 0; si < asset.physics.solids.size(); ++si) {
            const auto& solid = asset.physics.solids[si];
            QStringList geoNames;
            for (int hi = 0; hi < solid.hulls.size(); ++hi) {
                const auto& hull = solid.hulls[hi];
                if (!hull.vertices.isEmpty() && hull.indices.size() >= 3) {
                    geoNames.push_back(ModelFbxWriter::physicsHullGeometryName(si, hi));
                }
            }
            if (geoNames.isEmpty()) {
                continue;
            }

            const QString surf = solid.surfaceProp.isEmpty() ? defaultSurface : solid.surfaceProp;
            const QString rawName = !solid.name.isEmpty()
                ? solid.name
                : (!solid.parentBoneName.isEmpty() ? solid.parentBoneName : QStringLiteral("solid_%1").arg(si));
            const QString nodeName = sanitizeNodeName(rawName, QStringLiteral("solid_%1").arg(si));

            out += QStringLiteral("\t\t\t\t\t{\n");
            out += QStringLiteral("\t\t\t\t\t\t_class = \"PhysicsHullFile\"\n");
            out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(nodeName));
            out += QStringLiteral("\t\t\t\t\t\tparent_bone = \"%1\"\n").arg(escapeKv3(solid.parentBoneName));
            out += QStringLiteral("\t\t\t\t\t\tsurface_prop = \"%1\"\n").arg(escapeKv3(surf));
            out += QStringLiteral("\t\t\t\t\t\tcollision_prop = \"default\"\n");
            out += QStringLiteral("\t\t\t\t\t\trecenter_on_parent_bone = false\n");
            out += QStringLiteral("\t\t\t\t\t\toffset_origin = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\toffset_angles = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\tfilename = \"%1\"\n").arg(escapeKv3(physPath));
            out += QStringLiteral("\t\t\t\t\t\timport_scale = 1.0\n");
            out += QStringLiteral("\t\t\t\t\t\tfaceMergeAngle = 10.0\n");
            out += QStringLiteral("\t\t\t\t\t\tmaxHullVertices = 0\n");
            out += QStringLiteral("\t\t\t\t\t\timport_mode = \"HullPerMesh\"\n");
            out += QStringLiteral("\t\t\t\t\t\tsmall_element_threshold = 0.0\n");
            out += QStringLiteral("\t\t\t\t\t\tthin_element_threshold = 0.0\n");
            out += QStringLiteral("\t\t\t\t\t\toptimization_algorithm = \"QEM\"\n");
            out += QStringLiteral("\t\t\t\t\t\timport_filter = \n\t\t\t\t\t\t{\n");
            out += QStringLiteral("\t\t\t\t\t\t\texclude_by_default = true\n");
            out += QStringLiteral("\t\t\t\t\t\t\texception_list = \n\t\t\t\t\t\t\t[\n");
            for (const auto& gn : geoNames) {
                out += QStringLiteral("\t\t\t\t\t\t\t\t\"%1\",\n").arg(escapeKv3(gn));
            }
            out += QStringLiteral("\t\t\t\t\t\t\t]\n");
            out += QStringLiteral("\t\t\t\t\t\t}\n");
            out += QStringLiteral("\t\t\t\t\t},\n");
        }

        // Ragdoll joints -> PhysicsJointConical
        for (const auto& rc : asset.physics.ragdollConstraints) {
            if (rc.parentBoneName.isEmpty() || rc.childBoneName.isEmpty()) {
                continue;
            }
            const float swingY = std::max(std::abs(rc.yMin), std::abs(rc.yMax));
            const float swingZ = std::max(std::abs(rc.zMin), std::abs(rc.zMax));
            const float swingLimit = std::clamp(std::max(swingY, swingZ), 0.0f, 180.0f);
            const bool enableSwing = (rc.yMin != 0.0f || rc.yMax != 0.0f || rc.zMin != 0.0f || rc.zMax != 0.0f);
            const bool enableTwist = (rc.xMin != 0.0f || rc.xMax != 0.0f);

            out += QStringLiteral("\t\t\t\t\t{\n");
            out += QStringLiteral("\t\t\t\t\t\t_class = \"PhysicsJointConical\"\n");
            out += QStringLiteral("\t\t\t\t\t\tparent_body = \"%1\"\n").arg(escapeKv3(rc.parentBoneName));
            out += QStringLiteral("\t\t\t\t\t\tchild_body = \"%1\"\n").arg(escapeKv3(rc.childBoneName));
            out += QStringLiteral("\t\t\t\t\t\tanchor_origin = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\tanchor_angles = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\tenable_swing_limit = %1\n").arg(formatBool(enableSwing));
            out += QStringLiteral("\t\t\t\t\t\tswing_limit = %1\n").arg(formatFloat(swingLimit));
            out += QStringLiteral("\t\t\t\t\t\tswing_offset_angle = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\tenable_twist_limit = %1\n").arg(formatBool(enableTwist));
            out += QStringLiteral("\t\t\t\t\t\tmin_twist_angle = %1\n").arg(formatFloat(rc.xMin));
            out += QStringLiteral("\t\t\t\t\t\tmax_twist_angle = %1\n").arg(formatFloat(rc.xMax));
            out += QStringLiteral("\t\t\t\t\t},\n");
        }
    }

    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");

    // PhysicsBodyMarkupList
    QVector<int> markupSolidIndices;
    for (int si = 0; si < asset.physics.solids.size(); ++si) {
        const auto& s = asset.physics.solids[si];
        if (s.mass > 0.0f || s.damping > 0.0f || s.rotDamping > 0.0f || std::abs(s.inertia - 1.0f) > 1e-4f) {
            markupSolidIndices.push_back(si);
        }
    }

    if (!markupSolidIndices.isEmpty() || asset.physics.totalMass > 0.0f) {
        out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"PhysicsBodyMarkupList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
        if (asset.physics.solids.size() == 1) {
            const auto& s = asset.physics.solids[0];
            const float mass = (s.mass > 0.0f) ? s.mass : asset.physics.totalMass;
            out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"PhysicsBodyMarkup\"\n");
            out += QStringLiteral("\t\t\t\t\t\ttarget_body = \"\"\n");
            out += QStringLiteral("\t\t\t\t\t\tmass_override = %1\n").arg(formatFloat(mass));
            out += QStringLiteral("\t\t\t\t\t\tinertia_scale = %1\n").arg(formatFloat(s.inertia > 0.0f ? s.inertia : 1.0f));
            out += QStringLiteral("\t\t\t\t\t\tlinear_damping = %1\n").arg(formatFloat(s.damping));
            out += QStringLiteral("\t\t\t\t\t\tangular_damping = %1\n").arg(formatFloat(s.rotDamping));
            out += QStringLiteral("\t\t\t\t\t\tuse_mass_center_override = false\n");
            out += QStringLiteral("\t\t\t\t\t\tmass_center_override = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t},\n");
        } else {
            for (int si : markupSolidIndices) {
                const auto& s = asset.physics.solids[si];
                const QString target = !s.parentBoneName.isEmpty() ? s.parentBoneName : s.name;
                out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"PhysicsBodyMarkup\"\n");
                out += QStringLiteral("\t\t\t\t\t\ttarget_body = \"%1\"\n").arg(escapeKv3(target));
                out += QStringLiteral("\t\t\t\t\t\tmass_override = %1\n").arg(formatFloat(s.mass));
                out += QStringLiteral("\t\t\t\t\t\tinertia_scale = %1\n").arg(formatFloat(s.inertia > 0.0f ? s.inertia : 1.0f));
                out += QStringLiteral("\t\t\t\t\t\tlinear_damping = %1\n").arg(formatFloat(s.damping));
                out += QStringLiteral("\t\t\t\t\t\tangular_damping = %1\n").arg(formatFloat(s.rotDamping));
                out += QStringLiteral("\t\t\t\t\t\tuse_mass_center_override = false\n");
                out += QStringLiteral("\t\t\t\t\t\tmass_center_override = [ 0.0, 0.0, 0.0 ]\n");
                out += QStringLiteral("\t\t\t\t\t},\n");
            }
        }
        out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
    }
}

void writeSkeletonAndBoneMarkup(QString& out, const ModelAsset& asset, const VmdlWriteRequest& req) {
    if (asset.bones.isEmpty()) {
        return;
    }

    bool hasDoNotDiscardBone = false;
    for (const auto& b : asset.bones) {
        if (b.doNotDiscard) {
            hasDoNotDiscardBone = true;
            break;
        }
    }

    if (hasDoNotDiscardBone) {
        const int nb = static_cast<int>(asset.bones.size());
        QVector<QVector<int>> childrenOf(nb);
        QVector<int> roots;
        for (int i = 0; i < nb; ++i) {
            const int p = asset.bones[i].parentIndex;
            if (p >= 0 && p < nb && p != i) {
                childrenOf[p].push_back(i);
            } else {
                roots.push_back(i);
            }
        }

        QVector<bool> visited(nb, false);
        auto emitBone = [&](auto& self, int bi, int ind) -> void {
            if (bi < 0 || bi >= nb || visited[bi]) {
                return;
            }
            visited[bi] = true;
            const auto& b = asset.bones[bi];
            const auto angles = quatToQAngleDeg(b.quat);
            const QString pad = indentStr(ind);
            const QString pad1 = indentStr(ind + 1);

            out += QStringLiteral("%1{\n").arg(pad);
            out += QStringLiteral("%1_class = \"Bone\"\n").arg(pad1);
            out += QStringLiteral("%1name = \"%2\"\n").arg(pad1, escapeKv3(b.name));
            out += QStringLiteral("%1origin = %2\n").arg(pad1, formatVec3(b.pos));
            out += QStringLiteral("%1angles = %2\n").arg(pad1, formatVec3(angles));
            out += QStringLiteral("%1do_not_discard = %2\n").arg(pad1, formatBool(b.doNotDiscard));
            if (!childrenOf[bi].isEmpty()) {
                out += QStringLiteral("%1children = \n%1[\n").arg(pad1);
                for (int ch : childrenOf[bi]) {
                    self(self, ch, ind + 2);
                }
                out += QStringLiteral("%1]\n").arg(pad1);
            }
            out += QStringLiteral("%1},\n").arg(pad);
        };

        out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"Skeleton\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
        for (int r : roots) {
            emitBone(emitBone, r, 5);
        }
        out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
    }

    if (req.config.preserveAllBones || !asset.primaryRootBoneName.isEmpty() || !asset.animGraph2Bindings.isEmpty()) {
        out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"BoneMarkupList\"\n");
        out += QStringLiteral("\t\t\t\tbone_cull_type = \"%1\"\n")
                   .arg(req.config.preserveAllBones ? QStringLiteral("None") : QStringLiteral("Aggressive"));
        out += QStringLiteral("\t\t\t\tprimary_root_bone = \"%1\"\n").arg(escapeKv3(asset.primaryRootBoneName));
        out += QStringLiteral("\t\t\t},\n");
    }
}

void writeAnimGraph2List(QString& out, const ModelAsset& asset) {
    if (asset.animGraph2Bindings.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"AnimGraph2List\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    bool emittedDefault = false;
    for (const auto& b : asset.animGraph2Bindings) {
        if (b.graphPath.isEmpty()) {
            continue;
        }
        const QString path = normalizeRelPath(b.graphPath);
        if (b.identifier.isEmpty() && !emittedDefault) {
            emittedDefault = true;
            out += QStringLiteral("\t\t\t\t\t{\n");
            out += QStringLiteral("\t\t\t\t\t\t_class = \"DefaultAnimGraph2\"\n");
            out += QStringLiteral("\t\t\t\t\t\tfilename = \"%1\"\n").arg(escapeKv3(path));
            out += QStringLiteral("\t\t\t\t\t},\n");
        } else {
            out += QStringLiteral("\t\t\t\t\t{\n");
            out += QStringLiteral("\t\t\t\t\t\t_class = \"AnimGraph2\"\n");
            out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(b.identifier));
            out += QStringLiteral("\t\t\t\t\t\tfilename = \"%1\"\n").arg(escapeKv3(path));
            out += QStringLiteral("\t\t\t\t\t},\n");
        }
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeNmSkeletonList(QString& out, const ModelAsset& asset) {
    if (asset.nmSkeletonBindings.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"NmSkeletonList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (const auto& b : asset.nmSkeletonBindings) {
        if (b.skeletonPath.isEmpty()) {
            continue;
        }
        out += QStringLiteral("\t\t\t\t\t{\n");
        out += QStringLiteral("\t\t\t\t\t\t_class = \"NmSkeletonReference\"\n");
        out += QStringLiteral("\t\t\t\t\t\tfilename = \"%1\"\n").arg(escapeKv3(normalizeRelPath(b.skeletonPath)));
        // CRITICAL: keep false for addon VMDLs (true requires source .vnmskel and fails RC)
        out += QStringLiteral("\t\t\t\t\t\tdo_not_discard_skeleton_bones = %1\n").arg(formatBool(b.doNotDiscardSkeletonBones));
        out += QStringLiteral("\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeAnimConstraintList(QString& out, const ModelAsset& asset) {
    if (asset.boneConstraints.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"AnimConstraintList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (const auto& c : asset.boneConstraints) {
        if (c.constrainedBone.isEmpty() || c.parentBone.isEmpty()) {
            continue;
        }

        const char* clsName = "AnimConstraintParent";
        switch (c.kind) {
        case ModelBoneConstraintKind::Parent:
            clsName = "AnimConstraintParent";
            break;
        case ModelBoneConstraintKind::Orient:
            clsName = "AnimConstraintOrient";
            break;
        case ModelBoneConstraintKind::Point:
            clsName = "AnimConstraintPoint";
            break;
        case ModelBoneConstraintKind::Aim:
            clsName = "AnimConstraintAim";
            break;
        case ModelBoneConstraintKind::TiltTwist:
            clsName = "AnimConstraintTiltTwist";
            break;
        }

        out += QStringLiteral("\t\t\t\t\t{\n");
        out += QStringLiteral("\t\t\t\t\t\t_class = \"%1\"\n").arg(QLatin1String(clsName));
        if (!c.name.isEmpty()) {
            out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n")
                       .arg(escapeKv3(sanitizeNodeName(c.name, QStringLiteral("constraint"))));
        }

        if (c.kind == ModelBoneConstraintKind::TiltTwist) {
            out += QStringLiteral("\t\t\t\t\t\tinput_axis = %1\n").arg(c.tiltAxis);
            out += QStringLiteral("\t\t\t\t\t\tslave_axis = %1\n").arg(c.twistAxis);
            out += QStringLiteral("\t\t\t\t\t\tchildren = \n\t\t\t\t\t\t[\n");
            out += QStringLiteral("\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\t_class = \"AnimConstraintBoneInput\"\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tparent_bone = \"%1\"\n").arg(escapeKv3(c.parentBone));
            out += QStringLiteral("\t\t\t\t\t\t\t\trelative_origin = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\trelative_angles = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tweight = %1\n").arg(formatFloat(c.weight));
            out += QStringLiteral("\t\t\t\t\t\t\t},\n");
            out += QStringLiteral("\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\t_class = \"AnimConstraintSlave\"\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tparent_bone = \"%1\"\n").arg(escapeKv3(c.constrainedBone));
            out += QStringLiteral("\t\t\t\t\t\t\t\trelative_origin = %1\n").arg(formatVec3(c.slaveRelativeOrigin));
            out += QStringLiteral("\t\t\t\t\t\t\t\trelative_angles = %1\n").arg(formatVec3(c.slaveRelativeAngles));
            out += QStringLiteral("\t\t\t\t\t\t\t\tweight = %1\n").arg(formatFloat(c.weight));
            out += QStringLiteral("\t\t\t\t\t\t\t},\n");
            out += QStringLiteral("\t\t\t\t\t\t]\n");
        } else {
            out += QStringLiteral("\t\t\t\t\t\tconstrained_bone = \"%1\"\n").arg(escapeKv3(c.constrainedBone));
            out += QStringLiteral("\t\t\t\t\t\tweight = %1\n").arg(formatFloat(c.weight));
            if (c.kind == ModelBoneConstraintKind::Aim) {
                out += QStringLiteral("\t\t\t\t\t\taim_offset = %1\n").arg(formatVec3(c.rotationOffsetXyzDeg));
                out += QStringLiteral("\t\t\t\t\t\tup_vector = %1\n").arg(formatVec3(c.aimUpVector));
            } else {
                out += QStringLiteral("\t\t\t\t\t\ttranslation_offset = %1\n").arg(formatVec3(c.translationOffset));
                out += QStringLiteral("\t\t\t\t\t\trotation_offset_xyz = %1\n").arg(formatVec3(c.rotationOffsetXyzDeg));
            }
            out += QStringLiteral("\t\t\t\t\t\tchildren = \n\t\t\t\t\t\t[\n");
            out += QStringLiteral("\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\t_class = \"AnimConstraintBoneInput\"\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tparent_bone = \"%1\"\n").arg(escapeKv3(c.parentBone));
            out += QStringLiteral("\t\t\t\t\t\t\t\trelative_origin = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\trelative_angles = [ 0.0, 0.0, 0.0 ]\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tweight = %1\n").arg(formatFloat(c.weight));
            out += QStringLiteral("\t\t\t\t\t\t\t},\n");
            if (!c.secondaryParentBone.isEmpty()) {
                out += QStringLiteral("\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\t_class = \"AnimConstraintBoneInput\"\n");
                out += QStringLiteral("\t\t\t\t\t\t\t\tparent_bone = \"%1\"\n").arg(escapeKv3(c.secondaryParentBone));
                out += QStringLiteral("\t\t\t\t\t\t\t\trelative_origin = [ 0.0, 0.0, 0.0 ]\n");
                out += QStringLiteral("\t\t\t\t\t\t\t\trelative_angles = [ 0.0, 0.0, 0.0 ]\n");
                out += QStringLiteral("\t\t\t\t\t\t\t\tweight = %1\n").arg(formatFloat(c.secondaryWeight > 0.0f ? c.secondaryWeight : c.weight));
                out += QStringLiteral("\t\t\t\t\t\t\t},\n");
            }
            out += QStringLiteral("\t\t\t\t\t\t]\n");
        }
        out += QStringLiteral("\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeJiggleBoneList(QString& out, const ModelAsset& asset) {
    if (asset.jiggleBones.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"JiggleBoneList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (int i = 0; i < asset.jiggleBones.size(); ++i) {
        const auto& jb = asset.jiggleBones[i];
        if (jb.boneName.isEmpty()) {
            continue;
        }
        const bool isFlexible = (jb.flags & static_cast<int>(ModelJiggleBoneFlag::IsFlexible)) != 0;
        const bool isRigid = (jb.flags & static_cast<int>(ModelJiggleBoneFlag::IsRigid)) != 0;
        const bool hasYaw = (jb.flags & static_cast<int>(ModelJiggleBoneFlag::HasYawConstraint)) != 0;
        const bool hasPitch = (jb.flags & static_cast<int>(ModelJiggleBoneFlag::HasPitchConstraint)) != 0;
        const bool hasAngle = (jb.flags & static_cast<int>(ModelJiggleBoneFlag::HasAngleConstraint)) != 0;
        const bool hasLength = (jb.flags & static_cast<int>(ModelJiggleBoneFlag::HasLengthConstraint)) != 0;
        const bool hasBaseSpring = (jb.flags & static_cast<int>(ModelJiggleBoneFlag::HasBaseSpring)) != 0;

        // ModelDoc jiggle_type: 0 = Rigid, 1 = Flexible, 2 = Neither
        int jiggleType = 2;
        if (isRigid) {
            jiggleType = 0;
        } else if (isFlexible) {
            jiggleType = 1;
        }

        out += QStringLiteral("\t\t\t\t\t{\n");
        out += QStringLiteral("\t\t\t\t\t\t_class = \"JiggleBone\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"jiggle_%1\"\n").arg(escapeKv3(sanitizeNodeName(jb.boneName, QStringLiteral("bone_%1").arg(i))));
        out += QStringLiteral("\t\t\t\t\t\tjiggle_root_bone = \"%1\"\n").arg(escapeKv3(jb.boneName));
        out += QStringLiteral("\t\t\t\t\t\tjiggle_type = %1\n").arg(jiggleType);
        out += QStringLiteral("\t\t\t\t\t\tlength = %1\n").arg(formatFloat(jb.length > 0.0f ? jb.length : 1.0f));
        out += QStringLiteral("\t\t\t\t\t\ttip_mass = %1\n").arg(formatFloat(jb.tipMass));
        out += QStringLiteral("\t\t\t\t\t\thas_yaw_constraint = %1\n").arg(formatBool(hasYaw));
        out += QStringLiteral("\t\t\t\t\t\thas_pitch_constraint = %1\n").arg(formatBool(hasPitch));
        out += QStringLiteral("\t\t\t\t\t\thas_angle_constraint = %1\n").arg(formatBool(hasAngle));
        out += QStringLiteral("\t\t\t\t\t\thas_base_spring = %1\n").arg(formatBool(hasBaseSpring));
        out += QStringLiteral("\t\t\t\t\t\tallow_flex_length = %1\n").arg(formatBool(hasLength));
        out += QStringLiteral("\t\t\t\t\t\tangle_limit = %1\n").arg(formatFloat(jb.angleLimit));
        out += QStringLiteral("\t\t\t\t\t\tmin_yaw = %1\n").arg(formatFloat(jb.minYaw));
        out += QStringLiteral("\t\t\t\t\t\tmax_yaw = %1\n").arg(formatFloat(jb.maxYaw));
        out += QStringLiteral("\t\t\t\t\t\tyaw_stiffness = %1\n").arg(formatFloat(jb.yawStiffness));
        out += QStringLiteral("\t\t\t\t\t\tyaw_damping = %1\n").arg(formatFloat(jb.yawDamping));
        out += QStringLiteral("\t\t\t\t\t\tyaw_friction = %1\n").arg(formatFloat(jb.yawFriction));
        out += QStringLiteral("\t\t\t\t\t\tyaw_bounce = %1\n").arg(formatFloat(jb.yawBounce));
        out += QStringLiteral("\t\t\t\t\t\tmin_pitch = %1\n").arg(formatFloat(jb.minPitch));
        out += QStringLiteral("\t\t\t\t\t\tmax_pitch = %1\n").arg(formatFloat(jb.maxPitch));
        out += QStringLiteral("\t\t\t\t\t\tpitch_stiffness = %1\n").arg(formatFloat(jb.pitchStiffness));
        out += QStringLiteral("\t\t\t\t\t\tpitch_damping = %1\n").arg(formatFloat(jb.pitchDamping));
        out += QStringLiteral("\t\t\t\t\t\tpitch_friction = %1\n").arg(formatFloat(jb.pitchFriction));
        out += QStringLiteral("\t\t\t\t\t\tpitch_bounce = %1\n").arg(formatFloat(jb.pitchBounce));
        out += QStringLiteral("\t\t\t\t\t\talong_stiffness = %1\n").arg(formatFloat(jb.alongStiffness));
        out += QStringLiteral("\t\t\t\t\t\talong_damping = %1\n").arg(formatFloat(jb.alongDamping));
        if (hasBaseSpring) {
            out += QStringLiteral("\t\t\t\t\t\tbase_mass = %1\n").arg(formatFloat(jb.baseMass));
            out += QStringLiteral("\t\t\t\t\t\tbase_stiffness = %1\n").arg(formatFloat(jb.baseStiffness));
            out += QStringLiteral("\t\t\t\t\t\tbase_damping = %1\n").arg(formatFloat(jb.baseDamping));
            out += QStringLiteral("\t\t\t\t\t\tbase_left_min = %1\n").arg(formatFloat(jb.baseMinLeft));
            out += QStringLiteral("\t\t\t\t\t\tbase_left_max = %1\n").arg(formatFloat(jb.baseMaxLeft));
            out += QStringLiteral("\t\t\t\t\t\tbase_left_friction = %1\n").arg(formatFloat(jb.baseLeftFriction));
            out += QStringLiteral("\t\t\t\t\t\tbase_up_min = %1\n").arg(formatFloat(jb.baseMinUp));
            out += QStringLiteral("\t\t\t\t\t\tbase_up_max = %1\n").arg(formatFloat(jb.baseMaxUp));
            out += QStringLiteral("\t\t\t\t\t\tbase_up_friction = %1\n").arg(formatFloat(jb.baseUpFriction));
            out += QStringLiteral("\t\t\t\t\t\tbase_forward_min = %1\n").arg(formatFloat(jb.baseMinForward));
            out += QStringLiteral("\t\t\t\t\t\tbase_forward_max = %1\n").arg(formatFloat(jb.baseMaxForward));
            out += QStringLiteral("\t\t\t\t\t\tbase_forward_friction = %1\n").arg(formatFloat(jb.baseForwardFriction));
        }
        out += QStringLiteral("\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeAttachmentList(QString& out, const ModelAsset& asset) {
    if (asset.attachments.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"AttachmentList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (const auto& att : asset.attachments) {
        if (att.name.isEmpty()) {
            continue;
        }
        out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"Attachment\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(att.name));
        out += QStringLiteral("\t\t\t\t\t\tparent_bone = \"%1\"\n").arg(escapeKv3(att.parentBoneName));
        out += QStringLiteral("\t\t\t\t\t\trelative_origin = %1\n").arg(formatVec3(att.relativeOrigin));
        out += QStringLiteral("\t\t\t\t\t\trelative_angles = %1\n").arg(formatVec3(att.relativeAnglesDeg));
        out += QStringLiteral("\t\t\t\t\t\tweight = 1.0\n");
        out += QStringLiteral("\t\t\t\t\t\tignore_rotation = %1\n").arg(formatBool(att.ignoreRotation));
        out += QStringLiteral("\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeHitboxSetList(QString& out, const ModelAsset& asset) {
    if (asset.hitboxSets.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"HitboxSetList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (const auto& hs : asset.hitboxSets) {
        if (hs.hitboxes.isEmpty()) {
            continue;
        }
        const QString setName = hs.name.isEmpty() ? QStringLiteral("default") : hs.name;
        out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"HitboxSet\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(setName));
        out += QStringLiteral("\t\t\t\t\t\tchildren = \n\t\t\t\t\t\t[\n");
        for (int i = 0; i < hs.hitboxes.size(); ++i) {
            const auto& hb = hs.hitboxes[i];
            const QString rawHbName = !hb.name.isEmpty()
                ? hb.name
                : (!hb.boneName.isEmpty() ? hb.boneName : QStringLiteral("hitbox_%1").arg(i));
            const QString hbName = sanitizeNodeName(rawHbName, QStringLiteral("hitbox_%1").arg(i));
            out += QStringLiteral("\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\t_class = \"Hitbox\"\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(hbName));
            out += QStringLiteral("\t\t\t\t\t\t\t\tparent_bone = \"%1\"\n").arg(escapeKv3(hb.boneName));
            out += QStringLiteral("\t\t\t\t\t\t\t\tsurface_property = \"\"\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\ttranslation_only = false\n");
            out += QStringLiteral("\t\t\t\t\t\t\t\tgroup_id = %1\n").arg(hb.group);
            out += QStringLiteral("\t\t\t\t\t\t\t\thitbox_mins = %1\n").arg(formatVec3(hb.mins));
            out += QStringLiteral("\t\t\t\t\t\t\t\thitbox_maxs = %1\n").arg(formatVec3(hb.maxs));
            out += QStringLiteral("\t\t\t\t\t\t\t},\n");
        }
        out += QStringLiteral("\t\t\t\t\t\t]\n\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeAnimationList(QString& out, const ModelAsset& asset, const VmdlWriteRequest& req) {
    if (!req.config.importAnimations || req.animations.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"AnimationList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (const auto& anim : req.animations) {
        const ModelSequence* seq = (anim.sequenceIndex >= 0 && anim.sequenceIndex < asset.sequences.size())
            ? &asset.sequences[anim.sequenceIndex]
            : nullptr;

        const QString name = !anim.name.isEmpty() ? anim.name : (seq ? seq->name : QStringLiteral("anim"));
        const QString activityName = seq ? seq->activityName : QString();
        const int activityWeight = (seq && seq->activityWeight > 0) ? seq->activityWeight : 1;
        const bool looping = seq ? seq->isLooping : false;
        const bool delta = seq ? seq->isDelta : false;
        const int endFrame = (seq && seq->numFrames > 0) ? (seq->numFrames - 1) : 0;
        const float fps = (seq && seq->fps > 0.0f) ? seq->fps : 30.0f;

        out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"AnimFile\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(name));
        out += QStringLiteral("\t\t\t\t\t\tactivity_name = \"%1\"\n").arg(escapeKv3(activityName));
        out += QStringLiteral("\t\t\t\t\t\tactivity_weight = %1\n").arg(activityWeight);
        out += QStringLiteral("\t\t\t\t\t\tweight_list_name = \"\"\n");
        out += QStringLiteral("\t\t\t\t\t\tfade_in_time = 0.2\n");
        out += QStringLiteral("\t\t\t\t\t\tfade_out_time = 0.2\n");
        out += QStringLiteral("\t\t\t\t\t\tlooping = %1\n").arg(formatBool(looping));
        out += QStringLiteral("\t\t\t\t\t\tdelta = %1\n").arg(formatBool(delta));
        out += QStringLiteral("\t\t\t\t\t\tworldSpace = false\n");
        out += QStringLiteral("\t\t\t\t\t\thidden = false\n");
        out += QStringLiteral("\t\t\t\t\t\tanim_markup_ordered = false\n");
        out += QStringLiteral("\t\t\t\t\t\tdisable_compression = false\n");
        out += QStringLiteral("\t\t\t\t\t\tsource_filename = \"%1\"\n").arg(escapeKv3(normalizeRelPath(anim.relativeFbxPath)));
        out += QStringLiteral("\t\t\t\t\t\tstart_frame = 0\n");
        out += QStringLiteral("\t\t\t\t\t\tend_frame = %1\n").arg(endFrame);
        out += QStringLiteral("\t\t\t\t\t\tframerate = %1\n").arg(formatFloat(fps));
        out += QStringLiteral("\t\t\t\t\t\treverse = false\n");

        if (seq && !seq->events.isEmpty()) {
            out += QStringLiteral("\t\t\t\t\t\tchildren = \n\t\t\t\t\t\t[\n");
            for (const auto& ev : seq->events) {
                if (ev.eventName.isEmpty()) {
                    continue;
                }
                out += QStringLiteral("\t\t\t\t\t\t\t{\n\t\t\t\t\t\t\t\t_class = \"AnimEvent\"\n");
                out += QStringLiteral("\t\t\t\t\t\t\t\tevent_class = \"%1\"\n").arg(escapeKv3(ev.eventName));
                out += QStringLiteral("\t\t\t\t\t\t\t\tevent_frame = %1\n").arg(ev.frame);
                out += QStringLiteral("\t\t\t\t\t\t\t\tevent_keys = \n\t\t\t\t\t\t\t\t{\n");
                if (!ev.options.isEmpty()) {
                    out += QStringLiteral("\t\t\t\t\t\t\t\t\toptions = \"%1\"\n").arg(escapeKv3(ev.options));
                }
                out += QStringLiteral("\t\t\t\t\t\t\t\t}\n");
                out += QStringLiteral("\t\t\t\t\t\t\t},\n");
            }
            out += QStringLiteral("\t\t\t\t\t\t]\n");
        }
        out += QStringLiteral("\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n");
    out += QStringLiteral("\t\t\t\tdefault_root_bone_name = \"%1\"\n").arg(escapeKv3(asset.primaryRootBoneName));
    out += QStringLiteral("\t\t\t},\n");
}

void writeMorphControlList(QString& out, const ModelAsset& asset) {
    QStringList morphNames;
    QSet<QString> seen;
    for (const auto& bp : asset.bodyParts) {
        for (const auto& sm : bp.subModels) {
            for (const auto& lod : sm.lods) {
                for (const auto& mesh : lod.meshes) {
                    for (const auto& fc : mesh.flexChannels) {
                        const QString name = fc.name.isEmpty()
                            ? QStringLiteral("flex_%1").arg(fc.flexDescIndex)
                            : fc.name;
                        if (!fc.deltas.isEmpty() && !seen.contains(name)) {
                            seen.insert(name);
                            morphNames.push_back(name);
                        }
                    }
                }
            }
        }
    }
    if (morphNames.isEmpty()) {
        return;
    }

    out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"MorphControlList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
    for (const auto& mn : morphNames) {
        out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"MorphControl\"\n");
        out += QStringLiteral("\t\t\t\t\t\tname = \"%1\"\n").arg(escapeKv3(mn));
        out += QStringLiteral("\t\t\t\t\t\tmin_value = 0.0\n");
        out += QStringLiteral("\t\t\t\t\t\tmax_value = 1.0\n");
        out += QStringLiteral("\t\t\t\t\t},\n");
    }
    out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
}

void writeGameDataAndBreakPieces(QString& out, const ModelAsset& asset) {
    if (asset.keyValuesText.trimmed().isEmpty()) {
        return;
    }

    const auto kvNodes = parseS1KeyValues(asset.keyValuesText);
    const S1KvNode* propData = findKvBlock(kvNodes, QStringLiteral("prop_data"));
    if (propData && !propData->children.isEmpty()) {
        out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"GameDataList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
        out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"GenericGameData\"\n");
        out += QStringLiteral("\t\t\t\t\t\tgame_class = \"prop_data\"\n");
        out += QStringLiteral("\t\t\t\t\t\tgame_keys = \n\t\t\t\t\t\t{\n");

        for (const auto& ch : propData->children) {
            if (ch.isBlock || ch.key.isEmpty()) {
                continue;
            }
            const QString keyLow = ch.key.toLower();
            const QString valTrim = ch.value.trimmed();
            if (keyLow == QStringLiteral("allowstatic") || keyLow == QStringLiteral("bakelighting") ||
                keyLow == QStringLiteral("spawn_motion_disabled")) {
                const bool b = (valTrim == QStringLiteral("1") || valTrim.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0);
                out += QStringLiteral("\t\t\t\t\t\t\t%1 = %2\n").arg(keyLow, formatBool(b));
            } else if (keyLow == QStringLiteral("health") || keyLow.startsWith(QStringLiteral("dmg."))) {
                bool ok = false;
                const double num = valTrim.toDouble(&ok);
                if (ok) {
                    out += QStringLiteral("\t\t\t\t\t\t\t%1 = %2\n").arg(keyLow, formatFloat(num));
                } else {
                    out += QStringLiteral("\t\t\t\t\t\t\t%1 = \"%2\"\n").arg(keyLow, escapeKv3(valTrim));
                }
            } else {
                out += QStringLiteral("\t\t\t\t\t\t\t%1 = \"%2\"\n").arg(escapeKv3(ch.key), escapeKv3(valTrim));
            }
        }

        out += QStringLiteral("\t\t\t\t\t\t}\n\t\t\t\t\t},\n");
        out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
    }

    // Parse "break" entries inside $keyvalues (each "break { model ... fadetime ... }" block)
    QVector<const S1KvNode*> breakBlocks;
    auto collectBreaks = [&](auto& self, const QVector<S1KvNode>& nodes) -> void {
        for (const auto& n : nodes) {
            if (!n.isBlock) {
                continue;
            }
            if (n.key.compare(QStringLiteral("break"), Qt::CaseInsensitive) == 0) {
                breakBlocks.push_back(&n);
            } else {
                self(self, n.children);
            }
        }
    };
    collectBreaks(collectBreaks, kvNodes);

    if (!breakBlocks.isEmpty()) {
        out += QStringLiteral("\t\t\t{\n\t\t\t\t_class = \"BreakPieceList\"\n\t\t\t\tchildren = \n\t\t\t\t[\n");
        for (const auto* bb : breakBlocks) {
            QString pieceModel;
            float fadeTime = 0.0f;
            bool isRagdoll = false;
            QString placementBone;
            for (const auto& ch : bb->children) {
                if (ch.isBlock) {
                    continue;
                }
                const QString k = ch.key.toLower();
                if (k == QStringLiteral("model")) {
                    pieceModel = normalizeRelPath(ch.value.trimmed());
                    if (!pieceModel.startsWith(QStringLiteral("models/"), Qt::CaseInsensitive)) {
                        pieceModel.prepend(QStringLiteral("models/"));
                    }
                    if (pieceModel.endsWith(QStringLiteral(".mdl"), Qt::CaseInsensitive)) {
                        pieceModel.chop(4);
                        pieceModel += QStringLiteral(".vmdl");
                    } else if (!pieceModel.endsWith(QStringLiteral(".vmdl"), Qt::CaseInsensitive)) {
                        pieceModel += QStringLiteral(".vmdl");
                    }
                } else if (k == QStringLiteral("fadetime")) {
                    fadeTime = ch.value.toFloat();
                } else if (k == QStringLiteral("ragdoll")) {
                    isRagdoll = (ch.value.trimmed() == QStringLiteral("1"));
                } else if (k == QStringLiteral("placementbone")) {
                    placementBone = ch.value.trimmed();
                }
            }
            if (pieceModel.isEmpty()) {
                continue;
            }
            out += QStringLiteral("\t\t\t\t\t{\n\t\t\t\t\t\t_class = \"BreakPieceExternal\"\n");
            out += QStringLiteral("\t\t\t\t\t\tplacement_mode = \"default\"\n");
            out += QStringLiteral("\t\t\t\t\t\tplacement_bone = \"%1\"\n").arg(escapeKv3(placementBone));
            out += QStringLiteral("\t\t\t\t\t\tplacement_attach = \"\"\n");
            out += QStringLiteral("\t\t\t\t\t\tis_ragdoll = %1\n").arg(formatBool(isRagdoll));
            out += QStringLiteral("\t\t\t\t\t\tmodel = \"%1\"\n").arg(escapeKv3(pieceModel));
            if (fadeTime > 0.0f) {
                out += QStringLiteral("\t\t\t\t\t\tfade_time = %1\n").arg(formatFloat(fadeTime));
            }
            out += QStringLiteral("\t\t\t\t\t},\n");
        }
        out += QStringLiteral("\t\t\t\t]\n\t\t\t},\n");
    }
}

} // namespace

// ============================================================================
// ModelVmdlWriter Public Methods
// ============================================================================

Core::Result<QString> ModelVmdlWriter::buildVmdlText(const VmdlWriteRequest& request) {
    if (!request.asset) {
        return Core::Result<QString>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::InvalidArgument,
                QCoreApplication::translate("ModelVmdlWriter", "Cannot build VMDL: ModelAsset pointer is null")));
    }

    const ModelAsset& asset = *request.asset;
    QString out;
    out.reserve(8192);

    out += QStringLiteral("<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} format:modeldoc41:version{12fc9d44-453a-4ae4-b4d9-7e2ac0bbd4e0} -->\n");
    out += QStringLiteral("{\n\trootNode = \n\t{\n\t\t_class = \"RootNode\"\n\t\tchildren = \n\t\t[\n");

    writeMaterialGroupList(out, request);
    writeRenderMeshList(out, request);
    writeBodyGroupList(out, asset, request);
    writeLodGroupList(out, request);
    writePhysicsShapeAndBodyLists(out, asset, request);
    writeSkeletonAndBoneMarkup(out, asset, request);
    writeAnimGraph2List(out, asset);
    writeNmSkeletonList(out, asset);
    writeAnimConstraintList(out, asset);
    writeJiggleBoneList(out, asset);
    writeAttachmentList(out, asset);
    writeHitboxSetList(out, asset);
    writeAnimationList(out, asset, request);
    writeMorphControlList(out, asset);
    writeGameDataAndBreakPieces(out, asset);

    out += QStringLiteral("\t\t]\n");
    out += QStringLiteral("\t\tmodel_archetype = \"\"\n");
    out += QStringLiteral("\t\tprimary_associated_entity = \"\"\n");
    out += QStringLiteral("\t\tanim_graph_name = \"\"\n");
    out += QStringLiteral("\t\tdocument_sub_type = \"ModelDocSubType_None\"\n");
    out += QStringLiteral("\t}\n}\n");

    return Core::Result<QString>::success(std::move(out));
}

Core::Result<void> ModelVmdlWriter::writeVmdl(
    const Core::Path::FilesystemPath& outPath,
    const VmdlWriteRequest& request,
    const Core::Path::FilesystemPath& expectedBaseDir)
{
    if (outPath.isEmpty()) {
        return Core::Result<void>::failure(
            Core::Error::Error(
                Core::Error::ErrorCode::InvalidArgument,
                QCoreApplication::translate("ModelVmdlWriter", "VMDL output path is empty")));
    }

    Core::Error::ExecutionContext ctx{
        .stage = QStringLiteral("Writing modeldoc41 VMDL file"),
        .resourcePath = request.asset ? request.asset->canonicalModelPath : QString(),
        .targetPath = outPath.toString(),
    };

    return Core::Error::ExecutionGuard::guard([&]() -> Core::Result<void> {
        auto built = buildVmdlText(request);
        if (!built.isSuccess()) {
            return Core::Result<void>::failure(built.error(), built.message());
        }
        Core::FileSystem::AtomicFile::writeAtomic(outPath.toString(), built.value().toUtf8(), expectedBaseDir);
        return Core::Result<void>::success();
    }, ctx, QCoreApplication::translate("ModelVmdlWriter", "Failed to write modeldoc41 VMDL file"));
}

} // namespace Domain::Model
