#include "Domain/Model/Internal/PhyReader.h"
#include "Core/KeyValues/KeyValuesNode.h"
#include "Core/KeyValues/KeyValuesReader.h"
#include "Domain/Model/Internal/MdlStructs.h"
#include <QCoreApplication>
#include <QHash>
#include <QSet>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace Domain::Model::Internal {
namespace {

constexpr double kInchesPerMeter = 1.0 / 0.0254; // 39.37007874015748

template <typename T>
bool readPod(QByteArrayView bytes, int64_t offset, T& out) noexcept {
    if (offset < 0 || offset + static_cast<int64_t>(sizeof(T)) > bytes.size()) {
        return false;
    }
    std::memcpy(&out, bytes.data() + offset, sizeof(T));
    return true;
}

std::array<float, 3> applyPoseToBoneRigidInverse(
    const std::array<float, 12>& m,
    const std::array<float, 3>& p) noexcept
{
    // Source 1 poseToBone maps world -> bone-local: p_local = R * p_world + t
    // Rigid inverse: p_world = R^T * (p_local - t)
    const double dx = static_cast<double>(p[0]) - static_cast<double>(m[3]);
    const double dy = static_cast<double>(p[1]) - static_cast<double>(m[7]);
    const double dz = static_cast<double>(p[2]) - static_cast<double>(m[11]);

    const double wx = static_cast<double>(m[0]) * dx + static_cast<double>(m[4]) * dy + static_cast<double>(m[8]) * dz;
    const double wy = static_cast<double>(m[1]) * dx + static_cast<double>(m[5]) * dy + static_cast<double>(m[9]) * dz;
    const double wz = static_cast<double>(m[2]) * dx + static_cast<double>(m[6]) * dy + static_cast<double>(m[10]) * dz;
    return {static_cast<float>(wx), static_cast<float>(wy), static_cast<float>(wz)};
}

void parsePhyKeyValues(
    const QString& text,
    const QVector<ModelBone>& bones,
    ModelPhysicsData& outData,
    QStringList& warnings)
{
    if (text.trimmed().isEmpty()) {
        return;
    }

    Core::KeyValues::KeyValuesReader reader(text, Core::KeyValues::KeyValuesReadOptions::vdfDefault());
    Core::KeyValues::KeyValuesNode root;
    const auto res = reader.readDocument(root);
    if (res.isFailure()) {
        warnings.append(QStringLiteral("Failed to parse .phy KeyValues metadata: %1").arg(res.message()));
        return;
    }

    QHash<QString, int> boneLookup;
    boneLookup.reserve(bones.size());
    for (int i = 0; i < bones.size(); ++i) {
        boneLookup.insert(bones[i].name.toLower(), i);
    }

    for (const auto& child : root.children()) {
        if (!child.isSection()) {
            continue;
        }
        const QString secName = child.name().toLower();
        if (secName == QLatin1String("solid")) {
            const int solidIdx = child.propertyInt(QStringLiteral("index"), -1);
            if (solidIdx < 0 || solidIdx >= outData.solids.size()) {
                continue;
            }
            auto& solid = outData.solids[solidIdx];
            solid.name = child.property(QStringLiteral("name"), solid.name);
            solid.surfaceProp = child.property(QStringLiteral("surfaceprop"), solid.surfaceProp);
            solid.mass = static_cast<float>(child.propertyDouble(QStringLiteral("mass"), solid.mass));
            solid.volume = static_cast<float>(child.propertyDouble(QStringLiteral("volume"), solid.volume));
            solid.damping = static_cast<float>(child.propertyDouble(QStringLiteral("damping"), solid.damping));
            solid.rotDamping = static_cast<float>(child.propertyDouble(QStringLiteral("rotdamping"), solid.rotDamping));
            solid.inertia = static_cast<float>(child.propertyDouble(QStringLiteral("inertia"), solid.inertia));
            solid.drag = static_cast<float>(child.propertyDouble(QStringLiteral("drag"), solid.drag));

            if (solid.parentBoneIndex < 0 && !solid.name.isEmpty()) {
                const auto it = boneLookup.constFind(solid.name.toLower());
                if (it != boneLookup.constEnd()) {
                    solid.parentBoneIndex = it.value();
                    solid.parentBoneName = bones[it.value()].name;
                }
            }
        } else if (secName == QLatin1String("ragdollconstraint")) {
            ModelRagdollConstraint c;
            c.parentSolidIndex = child.propertyInt(QStringLiteral("parent"), -1);
            c.childSolidIndex = child.propertyInt(QStringLiteral("child"), -1);
            c.xMin = static_cast<float>(child.propertyDouble(QStringLiteral("xmin"), 0.0));
            c.xMax = static_cast<float>(child.propertyDouble(QStringLiteral("xmax"), 0.0));
            c.xFriction = static_cast<float>(child.propertyDouble(QStringLiteral("xfriction"), 0.0));
            c.yMin = static_cast<float>(child.propertyDouble(QStringLiteral("ymin"), 0.0));
            c.yMax = static_cast<float>(child.propertyDouble(QStringLiteral("ymax"), 0.0));
            c.yFriction = static_cast<float>(child.propertyDouble(QStringLiteral("yfriction"), 0.0));
            c.zMin = static_cast<float>(child.propertyDouble(QStringLiteral("zmin"), 0.0));
            c.zMax = static_cast<float>(child.propertyDouble(QStringLiteral("zmax"), 0.0));
            c.zFriction = static_cast<float>(child.propertyDouble(QStringLiteral("zfriction"), 0.0));
            outData.ragdollConstraints.append(std::move(c));
        } else if (secName == QLatin1String("editparams")) {
            outData.rootName = child.property(QStringLiteral("rootname"));
            outData.totalMass = static_cast<float>(child.propertyDouble(QStringLiteral("totalmass"), 0.0));
            outData.isConcave = child.propertyInt(QStringLiteral("concave"), 0) != 0;
        }
    }

    // Resolve ragdoll constraint bone names from solids
    for (auto& c : outData.ragdollConstraints) {
        if (c.parentSolidIndex >= 0 && c.parentSolidIndex < outData.solids.size()) {
            const auto& ps = outData.solids[c.parentSolidIndex];
            c.parentBoneName = !ps.parentBoneName.isEmpty() ? ps.parentBoneName : ps.name;
        }
        if (c.childSolidIndex >= 0 && c.childSolidIndex < outData.solids.size()) {
            const auto& cs = outData.solids[c.childSolidIndex];
            c.childBoneName = !cs.parentBoneName.isEmpty() ? cs.parentBoneName : cs.name;
        }
    }

    if (outData.totalMass <= 0.0f) {
        float sumMass = 0.0f;
        for (const auto& s : outData.solids) {
            sumMass += s.mass;
        }
        outData.totalMass = sumMass;
    }
}

} // namespace

Core::Result<ModelPhysicsData> PhyReader::read(
    QByteArrayView phyBytes,
    const QVector<ModelBone>& bones,
    QStringList& warnings,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<ModelPhysicsData>::cancelled();
    }

    PhyHeader hdr{};
    if (!readPod(phyBytes, 0, hdr) || hdr.size < static_cast<int32_t>(sizeof(PhyHeader))
        || hdr.size > phyBytes.size() || hdr.solidCount < 0 || hdr.solidCount > 4096) {
        return Core::Result<ModelPhysicsData>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Source1ModelParser", "Invalid or corrupted PHY collision header."),
            QStringLiteral("size=%1 hdr.size=%2 solidCount=%3").arg(phyBytes.size()).arg(hdr.size).arg(hdr.solidCount));
    }

    ModelPhysicsData data;
    data.solids.resize(hdr.solidCount);

    int64_t pos = hdr.size;
    int globalLedgeIdx = 0;

    for (int si = 0; si < hdr.solidCount; ++si) {
        if (token.isCancelled()) {
            return Core::Result<ModelPhysicsData>::cancelled();
        }

        auto& solid = data.solids[si];
        solid.solidIndex = si;

        int32_t solidSize = 0;
        if (!readPod(phyBytes, pos, solidSize) || solidSize <= 0) {
            warnings.append(QStringLiteral("PHY solid %1 has invalid size (%2).").arg(si).arg(solidSize));
            break;
        }
        const int64_t solidStart = pos + 4;
        const int64_t solidEnd = solidStart + solidSize;
        if (solidEnd > phyBytes.size()) {
            warnings.append(QStringLiteral("PHY solid %1 extends beyond end of file.").arg(si));
            break;
        }
        pos = solidEnd;

        // Detect standard 'VPHY' 28B header vs legacy headerless 'IVPS' at solidStart + 44
        int64_t surfStart = -1;
        if (solidStart + static_cast<int64_t>(sizeof(PhyCompactSurfaceHeader) + sizeof(IvpCompactSurface)) <= solidEnd
            && std::memcmp(phyBytes.data() + solidStart, "VPHY", 4) == 0) {
            surfStart = solidStart + static_cast<int64_t>(sizeof(PhyCompactSurfaceHeader));
        } else if (solidStart + static_cast<int64_t>(sizeof(IvpCompactSurface)) <= solidEnd
            && std::memcmp(phyBytes.data() + solidStart + 44, "IVPS", 4) == 0) {
            surfStart = solidStart;
        } else {
            warnings.append(QStringLiteral("PHY solid %1 has unrecognized surface header.").arg(si));
            continue;
        }

        IvpCompactSurface surf{};
        if (!readPod(phyBytes, surfStart, surf)) {
            continue;
        }
        const int64_t ltRoot = surfStart + surf.offsetLedgeTreeRoot;
        if (ltRoot < solidStart || ltRoot + static_cast<int64_t>(sizeof(IvpCompactLedgeTreeNode)) > solidEnd) {
            warnings.append(QStringLiteral("PHY solid %1 has out-of-bounds ledgetree root.").arg(si));
            continue;
        }

        // Iterative walk of ivp_compact_ledgetree_node binary tree
        QVector<int64_t> ledgeOffsets;
        std::vector<int64_t> stack;
        stack.push_back(ltRoot);
        QSet<int64_t> visited;
        constexpr int kMaxTreeNodes = 65536;

        while (!stack.empty() && visited.size() < kMaxTreeNodes) {
            const int64_t nodeOff = stack.back();
            stack.pop_back();
            if (visited.contains(nodeOff)) {
                continue;
            }
            if (nodeOff < solidStart || nodeOff + static_cast<int64_t>(sizeof(IvpCompactLedgeTreeNode)) > solidEnd) {
                continue;
            }
            visited.insert(nodeOff);

            IvpCompactLedgeTreeNode node{};
            if (!readPod(phyBytes, nodeOff, node)) {
                continue;
            }
            if (node.offsetRightNode == 0) {
                if (node.offsetCompactLedge != 0) {
                    ledgeOffsets.append(nodeOff + node.offsetCompactLedge);
                }
            } else {
                // Push right first so left (nodeOff + 28) is visited first
                stack.push_back(nodeOff + node.offsetRightNode);
                stack.push_back(nodeOff + static_cast<int64_t>(sizeof(IvpCompactLedgeTreeNode)));
            }
        }

        for (const int64_t loff : ledgeOffsets) {
            if (loff < solidStart || loff + static_cast<int64_t>(sizeof(IvpCompactLedge)) > solidEnd) {
                continue;
            }
            IvpCompactLedge ledge{};
            if (!readPod(phyBytes, loff, ledge) || ledge.nTriangles <= 0) {
                continue;
            }

            const int64_t ptsBase = loff + ledge.cPointOffset;
            if (ptsBase < solidStart || ptsBase >= solidEnd) {
                continue;
            }

            QVector<std::array<int, 3>> rawTris;
            rawTris.reserve(ledge.nTriangles);
            QVector<int> usedPointIndices;
            usedPointIndices.reserve(ledge.nTriangles * 3);

            for (int ti = 0; ti < ledge.nTriangles; ++ti) {
                const int64_t toff = loff + static_cast<int64_t>(sizeof(IvpCompactLedge))
                    + static_cast<int64_t>(ti) * static_cast<int64_t>(sizeof(IvpCompactTriangle));
                if (toff + static_cast<int64_t>(sizeof(IvpCompactTriangle)) > solidEnd) {
                    break;
                }
                IvpCompactTriangle tri{};
                readPod(phyBytes, toff, tri);
                const int v0 = static_cast<int>(tri.edges[0] & 0xFFFFu);
                const int v1 = static_cast<int>(tri.edges[1] & 0xFFFFu);
                const int v2 = static_cast<int>(tri.edges[2] & 0xFFFFu);
                rawTris.append({v0, v1, v2});
                usedPointIndices.append(v0);
                usedPointIndices.append(v1);
                usedPointIndices.append(v2);
            }

            if (rawTris.isEmpty()) {
                continue;
            }

            std::sort(usedPointIndices.begin(), usedPointIndices.end());
            usedPointIndices.erase(std::unique(usedPointIndices.begin(), usedPointIndices.end()), usedPointIndices.end());

            QHash<int, int> remap;
            remap.reserve(usedPointIndices.size());

            // Multi-solid ragdoll bone index (1-based in clientData)
            int boneIdx = -1;
            if (hdr.solidCount > 1 && ledge.clientData > 0) {
                const int candidateBone = ledge.clientData - 1;
                if (candidateBone >= 0 && candidateBone < bones.size()) {
                    boneIdx = candidateBone;
                    if (solid.parentBoneIndex < 0) {
                        solid.parentBoneIndex = boneIdx;
                        solid.parentBoneName = bones[boneIdx].name;
                    }
                }
            }

            ModelPhysicsHull hull;
            hull.solidIndex = si;
            hull.ledgeIndex = globalLedgeIdx++;
            hull.boneIndex = boneIdx;
            hull.vertices.reserve(usedPointIndices.size());

            bool allPointsValid = true;
            for (int newIdx = 0; newIdx < usedPointIndices.size(); ++newIdx) {
                const int oldIdx = usedPointIndices[newIdx];
                const int64_t ptOff = ptsBase + static_cast<int64_t>(oldIdx) * 16;
                float rawPt[3]{};
                if (ptOff < solidStart || ptOff + 12 > solidEnd) {
                    allPointsValid = false;
                    break;
                }
                std::memcpy(rawPt, phyBytes.data() + ptOff, 12);

                // IVP meters -> Source 1 inches: (+x*S, +z*S, -y*S)
                std::array<float, 3> p{
                    static_cast<float>(static_cast<double>(rawPt[0]) * kInchesPerMeter),
                    static_cast<float>(static_cast<double>(rawPt[2]) * kInchesPerMeter),
                    static_cast<float>(-static_cast<double>(rawPt[1]) * kInchesPerMeter)
                };

                if (boneIdx >= 0) {
                    p = applyPoseToBoneRigidInverse(bones[boneIdx].poseToBone, p);
                }

                remap.insert(oldIdx, newIdx);
                hull.vertices.append(p);
            }

            if (!allPointsValid || hull.vertices.isEmpty()) {
                continue;
            }

            // Compute centroid and verify outward CCW winding
            double cx = 0.0, cy = 0.0, cz = 0.0;
            for (const auto& v : hull.vertices) {
                cx += v[0];
                cy += v[1];
                cz += v[2];
            }
            const double invN = 1.0 / static_cast<double>(hull.vertices.size());
            cx *= invN;
            cy *= invN;
            cz *= invN;

            double signedVolSum = 0.0;
            hull.indices.reserve(rawTris.size() * 3);
            for (const auto& t : rawTris) {
                const int ra = remap.value(t[0], -1);
                const int rb = remap.value(t[1], -1);
                const int rc = remap.value(t[2], -1);
                if (ra < 0 || rb < 0 || rc < 0 || ra == rb || rb == rc || rc == ra) {
                    continue;
                }
                hull.indices.append(ra);
                hull.indices.append(rb);
                hull.indices.append(rc);

                const auto& p0 = hull.vertices[ra];
                const auto& p1 = hull.vertices[rb];
                const auto& p2 = hull.vertices[rc];
                const double ux = p1[0] - p0[0], uy = p1[1] - p0[1], uz = p1[2] - p0[2];
                const double vx = p2[0] - p0[0], vy = p2[1] - p0[1], vz = p2[2] - p0[2];
                const double nx = uy * vz - uz * vy;
                const double ny = uz * vx - ux * vz;
                const double nz = ux * vy - uy * vx;
                const double fx = (p0[0] + p1[0] + p2[0]) / 3.0 - cx;
                const double fy = (p0[1] + p1[1] + p2[1]) / 3.0 - cy;
                const double fz = (p0[2] + p1[2] + p2[2]) / 3.0 - cz;
                signedVolSum += nx * fx + ny * fy + nz * fz;
            }

            if (signedVolSum < 0.0) {
                for (int i = 0; i + 2 < hull.indices.size(); i += 3) {
                    std::swap(hull.indices[i + 1], hull.indices[i + 2]);
                }
            }

            if (!hull.indices.isEmpty()) {
                solid.hulls.append(std::move(hull));
            }
        }
    }

    // Parse trailing KeyValues text block (solid / ragdollconstraint / editparams)
    if (pos >= 0 && pos < phyBytes.size()) {
        const char* start = phyBytes.data() + pos;
        const int64_t maxLen = phyBytes.size() - pos;
        const void* nul = std::memchr(start, '\0', static_cast<size_t>(maxLen));
        const int64_t len = nul ? (static_cast<const char*>(nul) - start) : maxLen;
        data.rawKeyValuesText = QString::fromUtf8(start, static_cast<qsizetype>(len));
        parsePhyKeyValues(data.rawKeyValuesText, bones, data, warnings);
    }

    return Core::Result<ModelPhysicsData>::success(std::move(data));
}

} // namespace Domain::Model::Internal
