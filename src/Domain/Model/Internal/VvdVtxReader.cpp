#include "Domain/Model/Internal/VvdVtxReader.h"
#include "Domain/Model/Internal/AnimDecoder.h"
#include "Domain/Model/Internal/MdlStructs.h"
#include <QCoreApplication>
#include <QHash>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>

namespace Domain::Model::Internal {
namespace {

template <typename T>
bool readPod(QByteArrayView bytes, int64_t offset, T& out) noexcept {
    if (offset < 0 || offset + static_cast<int64_t>(sizeof(T)) > bytes.size()) {
        return false;
    }
    std::memcpy(&out, bytes.data() + offset, sizeof(T));
    return true;
}

struct RawVvdVertex {
    std::array<float, 3> pos{0.0f, 0.0f, 0.0f};
    std::array<float, 3> normal{0.0f, 0.0f, 1.0f};
    std::array<float, 2> uv0{0.0f, 0.0f};
    std::array<float, 2> uv1{0.0f, 0.0f};
    std::array<float, 3> boneWeights{0.0f, 0.0f, 0.0f};
    std::array<int, 3> boneIndices{0, 0, 0};
    int numBones = 0;
};

struct DedupVertexKey {
    int64_t px = 0;
    int64_t py = 0;
    int64_t pz = 0;
    int numBones = 0;
    int b0 = 0, b1 = 0, b2 = 0;
    int w0 = 0, w1 = 0, w2 = 0;

    bool operator==(const DedupVertexKey& other) const noexcept = default;
};

size_t qHash(const DedupVertexKey& k, size_t seed = 0) noexcept {
    size_t h = seed;
    auto mix = [&](uint64_t v) {
        h ^= std::hash<uint64_t>{}(v) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    };
    mix(static_cast<uint64_t>(k.px));
    mix(static_cast<uint64_t>(k.py));
    mix(static_cast<uint64_t>(k.pz));
    mix(static_cast<uint64_t>((k.numBones & 0xFF) | ((k.b0 & 0xFF) << 8) | ((k.b1 & 0xFF) << 16) | ((k.b2 & 0xFF) << 24)));
    mix(static_cast<uint64_t>(k.w0));
    mix(static_cast<uint64_t>(k.w1));
    mix(static_cast<uint64_t>(k.w2));
    return h;
}

DedupVertexKey makeDedupKey(const RawVvdVertex& v) noexcept {
    auto qPos = [](float f) -> int64_t {
        if (!std::isfinite(f)) {
            return 0;
        }
        return static_cast<int64_t>(std::llround(static_cast<double>(f) * 100000.0));
    };
    auto qW = [](float w) -> int {
        if (!std::isfinite(w)) {
            return 0;
        }
        return static_cast<int>(std::lround(static_cast<double>(w) * 10000.0));
    };

    DedupVertexKey k;
    k.px = qPos(v.pos[0]);
    k.py = qPos(v.pos[1]);
    k.pz = qPos(v.pos[2]);
    k.numBones = std::clamp(v.numBones, 0, 3);
    k.b0 = k.numBones > 0 ? v.boneIndices[0] : 0;
    k.b1 = k.numBones > 1 ? v.boneIndices[1] : 0;
    k.b2 = k.numBones > 2 ? v.boneIndices[2] : 0;
    k.w0 = k.numBones > 0 ? qW(v.boneWeights[0]) : 0;
    k.w1 = k.numBones > 1 ? qW(v.boneWeights[1]) : 0;
    k.w2 = k.numBones > 2 ? qW(v.boneWeights[2]) : 0;
    return k;
}

struct VtxLayoutCandidate {
    int stripGroupSize = 33;
    int stripSize = 35;
};

struct CandidateScore {
    bool valid = false;
    int exactOffsetMatches = 0;
    int stripGroupsChecked = 0;
};

CandidateScore validateVtxLayout(
    QByteArrayView vtxBytes,
    const VtxFileHeader& hdr,
    const QVector<MdlBodyPartDescriptor>& bodyPartDescs,
    VtxLayoutCandidate candidate) noexcept
{
    CandidateScore score;
    const int64_t totalSize = vtxBytes.size();
    const int bpCount = std::min(hdr.numBodyParts, static_cast<int>(bodyPartDescs.size()));
    if (bpCount <= 0) {
        score.valid = true;
        return score;
    }

    for (int bpIdx = 0; bpIdx < bpCount; ++bpIdx) {
        const int64_t bpOff = static_cast<int64_t>(hdr.bodyPartOffset) + static_cast<int64_t>(bpIdx) * sizeof(VtxBodyPartHeader);
        VtxBodyPartHeader vtxBp{};
        if (!readPod(vtxBytes, bpOff, vtxBp)) {
            return {};
        }
        const int modelCount = std::min(vtxBp.numModels, static_cast<int>(bodyPartDescs[bpIdx].subModels.size()));
        for (int mIdx = 0; mIdx < modelCount; ++mIdx) {
            const auto& subDesc = bodyPartDescs[bpIdx].subModels[mIdx];
            if (subDesc.numVertices <= 0 || subDesc.meshes.isEmpty()) {
                continue;
            }
            const int64_t mOff = bpOff + vtxBp.modelOffset + static_cast<int64_t>(mIdx) * sizeof(VtxModelHeader);
            VtxModelHeader vtxModel{};
            if (!readPod(vtxBytes, mOff, vtxModel)) {
                return {};
            }
            if (vtxModel.numLods <= 0) {
                continue;
            }
            // Validate LOD 0
            const int64_t lodOff = mOff + vtxModel.lodOffset;
            VtxModelLodHeader vtxLod{};
            if (!readPod(vtxBytes, lodOff, vtxLod)) {
                return {};
            }
            const int meshCount = std::min(vtxLod.numMeshes, static_cast<int>(subDesc.meshes.size()));
            for (int meIdx = 0; meIdx < meshCount; ++meIdx) {
                const int64_t meOff = lodOff + vtxLod.meshOffset + static_cast<int64_t>(meIdx) * sizeof(VtxMeshHeader);
                VtxMeshHeader vtxMesh{};
                if (!readPod(vtxBytes, meOff, vtxMesh)) {
                    return {};
                }
                if (vtxMesh.numStripGroups < 0 || vtxMesh.numStripGroups > 4096) {
                    return {};
                }
                for (int sgIdx = 0; sgIdx < vtxMesh.numStripGroups; ++sgIdx) {
                    const int64_t sgOff = meOff + vtxMesh.stripGroupHeaderOffset
                        + static_cast<int64_t>(sgIdx) * candidate.stripGroupSize;
                    if (sgOff < 0 || sgOff + candidate.stripGroupSize > totalSize) {
                        return {};
                    }
                    VtxStripGroupHeaderBase sg{};
                    if (!readPod(vtxBytes, sgOff, sg)) {
                        return {};
                    }
                    if (sg.numVerts < 0 || sg.numIndices < 0 || sg.numStrips < 0) {
                        return {};
                    }
                    if (sg.numVerts > 1'000'000 || sg.numIndices > 4'000'000 || sg.numStrips > 65536) {
                        return {};
                    }

                    const int64_t minPayloadOff = static_cast<int64_t>(vtxMesh.numStripGroups - sgIdx) * candidate.stripGroupSize;
                    if (sg.numVerts > 0) {
                        if ((sg.vertOffset >= 0 && sg.vertOffset < candidate.stripGroupSize)
                            || sgOff + sg.vertOffset < 0
                            || sgOff + sg.vertOffset + static_cast<int64_t>(sg.numVerts) * static_cast<int64_t>(sizeof(VtxVertex)) > totalSize) {
                            return {};
                        }
                        if (sg.vertOffset == minPayloadOff) {
                            ++score.exactOffsetMatches;
                        }
                    }
                    if (sg.numIndices > 0) {
                        if ((sg.indexOffset >= 0 && sg.indexOffset < candidate.stripGroupSize)
                            || sgOff + sg.indexOffset < 0
                            || sgOff + sg.indexOffset + static_cast<int64_t>(sg.numIndices) * 2 > totalSize) {
                            return {};
                        }
                    }
                    if (sg.numStrips > 0) {
                        if ((sg.stripOffset >= 0 && sg.stripOffset < candidate.stripGroupSize)
                            || sgOff + sg.stripOffset < 0
                            || sgOff + sg.stripOffset + static_cast<int64_t>(sg.numStrips) * candidate.stripSize > totalSize) {
                            return {};
                        }
                        if (sg.stripOffset == minPayloadOff) {
                            ++score.exactOffsetMatches;
                        }
                    }

                    int64_t sumStripIndices = 0;
                    for (int stIdx = 0; stIdx < sg.numStrips; ++stIdx) {
                        const int64_t stOff = sgOff + sg.stripOffset + static_cast<int64_t>(stIdx) * candidate.stripSize;
                        if (stOff < 0 || stOff + candidate.stripSize > totalSize) {
                            return {};
                        }
                        VtxStripHeaderBase st{};
                        if (!readPod(vtxBytes, stOff, st)) {
                            return {};
                        }
                        // Allow strip.flags == 0x00, 0x01 (TRILIST), 0x02 (TRISTRIP)
                        if ((st.flags & ~0x03u) != 0) {
                            return {};
                        }
                        if (st.numIndices < 0 || st.indexOffset < 0 || st.indexOffset + st.numIndices > sg.numIndices) {
                            return {};
                        }
                        if (st.numVerts < 0 || st.vertOffset < 0 || st.vertOffset + st.numVerts > sg.numVerts) {
                            return {};
                        }
                        sumStripIndices += st.numIndices;
                    }

                    if (sg.numStrips > 0 && sumStripIndices != sg.numIndices) {
                        return {};
                    }
                    ++score.stripGroupsChecked;
                }
            }
        }
    }

    score.valid = true;
    return score;
}

VtxLayoutCandidate detectVtxLayout(
    QByteArrayView vtxBytes,
    const VtxFileHeader& hdr,
    const QVector<MdlBodyPartDescriptor>& bodyPartDescs,
    QStringList& warnings) noexcept
{
    constexpr VtxLayoutCandidate kCand33{33, 35};
    constexpr VtxLayoutCandidate kCand25{25, 27};

    const CandidateScore s33 = validateVtxLayout(vtxBytes, hdr, bodyPartDescs, kCand33);
    const CandidateScore s25 = validateVtxLayout(vtxBytes, hdr, bodyPartDescs, kCand25);

    if (s33.valid && !s25.valid) {
        return kCand33;
    }
    if (s25.valid && !s33.valid) {
        return kCand25;
    }
    if (s33.valid && s25.valid) {
        if (s25.exactOffsetMatches > s33.exactOffsetMatches) {
            return kCand25;
        }
        return kCand33;
    }

    warnings.append(QStringLiteral("VTX layout auto-detection fell back to 33/35 byte structs."));
    return kCand33;
}

void parseMeshFlexes(
    QByteArrayView mdlBytes,
    const MdlMeshDescriptor& meshDesc,
    const QHash<int, int>& meshLocalVvdToDedup,
    const QStringList& flexDescNames,
    int mdlFlags,
    float vertAnimFixedPointScale,
    ModelMesh& outMesh)
{
    if (meshDesc.numFlexes <= 0 || meshDesc.flexIndex == 0) {
        return;
    }

    const bool useFixedPoint = ((mdlFlags & kStudioHdrFlagsVertAnimFixedPointScale) != 0)
        && (vertAnimFixedPointScale != 0.0f);

    auto decodeDelta = [&](uint16_t raw) -> float {
        if (useFixedPoint) {
            return static_cast<float>(static_cast<int16_t>(raw)) * vertAnimFixedPointScale;
        }
        return AnimDecoder::decodeFloat16(raw);
    };

    // Merge multiple StudioFlex entries that target the same flexDesc into one channel
    QHash<int, int> flexDescToChannelIdx;

    for (int fi = 0; fi < meshDesc.numFlexes; ++fi) {
        const int64_t flexOff = meshDesc.mdlMeshByteOffset + meshDesc.flexIndex
            + static_cast<int64_t>(fi) * sizeof(StudioFlex);
        StudioFlex sf{};
        if (!readPod(mdlBytes, flexOff, sf)) {
            break;
        }
        if (sf.numVerts <= 0 || sf.vertIndex == 0) {
            continue;
        }

        const int stride = (sf.vertAnimType == 1)
            ? static_cast<int>(sizeof(StudioVertAnimWrinkle))
            : static_cast<int>(sizeof(StudioVertAnim));

        int chIdx = flexDescToChannelIdx.value(sf.flexDesc, -1);
        if (chIdx < 0) {
            ModelFlexChannel ch;
            ch.flexDescIndex = sf.flexDesc;
            if (sf.flexDesc >= 0 && sf.flexDesc < flexDescNames.size()) {
                ch.name = flexDescNames[sf.flexDesc];
            } else {
                ch.name = QStringLiteral("flex_%1").arg(sf.flexDesc);
            }
            chIdx = static_cast<int>(outMesh.flexChannels.size());
            outMesh.flexChannels.append(std::move(ch));
            flexDescToChannelIdx.insert(sf.flexDesc, chIdx);
        }

        auto& channel = outMesh.flexChannels[chIdx];
        QHash<int, int> dedupToDeltaIdx;
        for (int di = 0; di < channel.deltas.size(); ++di) {
            dedupToDeltaIdx.insert(channel.deltas[di].vertexIndex, di);
        }

        for (int vi = 0; vi < sf.numVerts; ++vi) {
            const int64_t vaOff = flexOff + sf.vertIndex + static_cast<int64_t>(vi) * stride;
            StudioVertAnim va{};
            if (!readPod(mdlBytes, vaOff, va)) {
                break;
            }
            const auto it = meshLocalVvdToDedup.constFind(static_cast<int>(va.index));
            if (it == meshLocalVvdToDedup.constEnd()) {
                continue;
            }
            const int dedupVertIdx = it.value();
            const std::array<float, 3> posDelta{
                decodeDelta(va.delta[0]),
                decodeDelta(va.delta[1]),
                decodeDelta(va.delta[2])
            };
            const std::array<float, 3> nrmDelta{
                decodeDelta(va.nDelta[0]),
                decodeDelta(va.nDelta[1]),
                decodeDelta(va.nDelta[2])
            };

            if (!dedupToDeltaIdx.contains(dedupVertIdx)) {
                ModelFlexDelta d;
                d.vertexIndex = dedupVertIdx;
                d.posDelta = posDelta;
                d.normalDelta = nrmDelta;
                dedupToDeltaIdx.insert(dedupVertIdx, static_cast<int>(channel.deltas.size()));
                channel.deltas.append(d);
            }
        }
    }

    // Remove channels that ended up with no mapped deltas
    outMesh.flexChannels.erase(
        std::remove_if(outMesh.flexChannels.begin(), outMesh.flexChannels.end(),
            [](const ModelFlexChannel& c) { return c.deltas.isEmpty(); }),
        outMesh.flexChannels.end());
}

} // namespace

Core::Result<VvdVtxReadOutput> VvdVtxReader::read(
    QByteArrayView mdlBytes,
    QByteArrayView vvdBytes,
    QByteArrayView vtxBytes,
    const QVector<MdlBodyPartDescriptor>& bodyPartDescs,
    const QStringList& flexDescNames,
    int mdlFlags,
    float vertAnimFixedPointScale,
    bool importAllLods,
    bool importFlexes,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<VvdVtxReadOutput>::cancelled();
    }

    VvdHeader vvdHdr{};
    if (!readPod(vvdBytes, 0, vvdHdr) || vvdHdr.id != kVvdMagic || vvdHdr.version != kVvdVersion) {
        return Core::Result<VvdVtxReadOutput>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Source1ModelParser", "Invalid or unsupported VVD vertex file header."),
            QStringLiteral("Expected IDSV v4; size=%1").arg(vvdBytes.size()));
    }

    VtxFileHeader vtxHdr{};
    if (!readPod(vtxBytes, 0, vtxHdr) || vtxHdr.version != kVtxVersion) {
        return Core::Result<VvdVtxReadOutput>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Source1ModelParser", "Invalid or unsupported VTX topology file header."),
            QStringLiteral("Expected VTX v7; size=%1").arg(vtxBytes.size()));
    }

    const int nv0 = vvdHdr.numLodVertexes[0];
    if (nv0 < 0 || vvdHdr.vertexDataStart < 0
        || static_cast<int64_t>(vvdHdr.vertexDataStart) + static_cast<int64_t>(nv0) * static_cast<int64_t>(sizeof(VvdVertex)) > vvdBytes.size()) {
        return Core::Result<VvdVtxReadOutput>::failure(
            Core::Error::ErrorCode::CorruptedData,
            QCoreApplication::translate("Source1ModelParser", "VVD vertex buffer extends beyond end of file."),
            QStringLiteral("nv0=%1 vertexDataStart=%2 size=%3").arg(nv0).arg(vvdHdr.vertexDataStart).arg(vvdBytes.size()));
    }

    // Detect optional ExtraVertexData UV2 (0x04000000) after tangent array
    bool hasUv2 = false;
    QVector<std::array<float, 2>> rawUv2;
    if (vvdHdr.tangentDataStart > 0 && nv0 > 0) {
        const int64_t expectedEnd = static_cast<int64_t>(vvdHdr.tangentDataStart) + static_cast<int64_t>(nv0) * 16;
        if (vvdBytes.size() - expectedEnd >= static_cast<int64_t>(sizeof(VvdExtraVertexHeader) + sizeof(VvdExtraVertexAttribute))) {
            VvdExtraVertexHeader extraHdr{};
            if (readPod(vvdBytes, expectedEnd, extraHdr)
                && extraHdr.count > 0 && extraHdr.count < 16
                && extraHdr.totalBytes > 0
                && expectedEnd + extraHdr.totalBytes <= vvdBytes.size()) {
                for (int ei = 0; ei < extraHdr.count; ++ei) {
                    VvdExtraVertexAttribute attr{};
                    const int64_t attrOff = expectedEnd + sizeof(VvdExtraVertexHeader)
                        + static_cast<int64_t>(ei) * sizeof(VvdExtraVertexAttribute);
                    if (!readPod(vvdBytes, attrOff, attr)) {
                        break;
                    }
                    if (attr.type == 1 && attr.bytesPerVertex == 8) {
                        const int64_t uv2Base = expectedEnd + attr.offset;
                        if (uv2Base >= expectedEnd && uv2Base + static_cast<int64_t>(nv0) * 8 <= vvdBytes.size()) {
                            rawUv2.resize(nv0);
                            for (int i = 0; i < nv0; ++i) {
                                float uv[2]{};
                                std::memcpy(uv, vvdBytes.data() + uv2Base + static_cast<int64_t>(i) * 8, 8);
                                rawUv2[i] = {uv[0], uv[1]};
                            }
                            hasUv2 = true;
                            break;
                        }
                    }
                }
            }
        }
    }

    auto readRawVvdVertex = [&](int rawIdx) -> RawVvdVertex {
        RawVvdVertex rv;
        if (rawIdx < 0 || rawIdx >= nv0) {
            return rv;
        }
        VvdVertex vv{};
        if (!readPod(vvdBytes, static_cast<int64_t>(vvdHdr.vertexDataStart) + static_cast<int64_t>(rawIdx) * sizeof(VvdVertex), vv)) {
            return rv;
        }
        rv.pos = {vv.pos[0], vv.pos[1], vv.pos[2]};
        rv.normal = {vv.normal[0], vv.normal[1], vv.normal[2]};
        rv.uv0 = {vv.texCoord[0], vv.texCoord[1]};
        if (hasUv2 && rawIdx < rawUv2.size()) {
            rv.uv1 = rawUv2[rawIdx];
        }
        rv.boneWeights = {vv.boneWeight[0], vv.boneWeight[1], vv.boneWeight[2]};
        rv.boneIndices = {static_cast<int>(vv.bone[0]), static_cast<int>(vv.bone[1]), static_cast<int>(vv.bone[2])};
        rv.numBones = static_cast<int>(vv.numBones);
        return rv;
    };

    // Read fixup table if present
    QVector<VvdFixup> fixups;
    if (vvdHdr.numFixups > 0 && vvdHdr.fixupTableStart > 0) {
        fixups.reserve(vvdHdr.numFixups);
        for (int fi = 0; fi < vvdHdr.numFixups; ++fi) {
            VvdFixup fx{};
            if (!readPod(vvdBytes, static_cast<int64_t>(vvdHdr.fixupTableStart) + static_cast<int64_t>(fi) * sizeof(VvdFixup), fx)) {
                break;
            }
            fixups.append(fx);
        }
    }

    const int maxLodsToBuild = importAllLods ? std::clamp(vvdHdr.numLods, 1, 8) : 1;
    QVector<QVector<RawVvdVertex>> lodVertices(maxLodsToBuild);

    for (int lod = 0; lod < maxLodsToBuild; ++lod) {
        if (token.isCancelled()) {
            return Core::Result<VvdVtxReadOutput>::cancelled();
        }
        auto& dst = lodVertices[lod];
        if (!fixups.isEmpty()) {
            dst.reserve(std::max(0, vvdHdr.numLodVertexes[lod]));
            for (const auto& fx : fixups) {
                if (fx.lod >= lod && fx.numVertexes > 0) {
                    for (int j = 0; j < fx.numVertexes; ++j) {
                        dst.append(readRawVvdVertex(fx.sourceVertexId + j));
                    }
                }
            }
        } else {
            const int count = std::clamp(vvdHdr.numLodVertexes[lod], 0, nv0);
            dst.reserve(count);
            for (int i = 0; i < count; ++i) {
                dst.append(readRawVvdVertex(i));
            }
        }
    }

    VvdVtxReadOutput output;
    output.hasUv2 = hasUv2;

    const VtxLayoutCandidate layout = detectVtxLayout(vtxBytes, vtxHdr, bodyPartDescs, output.warnings);

    const int bpCount = std::min(vtxHdr.numBodyParts, static_cast<int>(bodyPartDescs.size()));
    output.bodyParts.reserve(bpCount);

    for (int bpIdx = 0; bpIdx < bpCount; ++bpIdx) {
        if (token.isCancelled()) {
            return Core::Result<VvdVtxReadOutput>::cancelled();
        }
        const auto& bpDesc = bodyPartDescs[bpIdx];
        ModelBodyPart outBp;
        outBp.name = bpDesc.name;
        outBp.base = bpDesc.base;

        const int64_t bpOff = static_cast<int64_t>(vtxHdr.bodyPartOffset) + static_cast<int64_t>(bpIdx) * sizeof(VtxBodyPartHeader);
        VtxBodyPartHeader vtxBp{};
        if (!readPod(vtxBytes, bpOff, vtxBp)) {
            output.bodyParts.append(std::move(outBp));
            continue;
        }

        const int modelCount = std::min(vtxBp.numModels, static_cast<int>(bpDesc.subModels.size()));
        outBp.subModels.reserve(modelCount);

        for (int mIdx = 0; mIdx < modelCount; ++mIdx) {
            const auto& subDesc = bpDesc.subModels[mIdx];
            ModelSubModel outSub;
            outSub.name = subDesc.name;

            if (subDesc.numVertices <= 0 || subDesc.meshes.isEmpty()) {
                outSub.isBlank = true;
                outBp.subModels.append(std::move(outSub));
                continue;
            }

            const int64_t mOff = bpOff + vtxBp.modelOffset + static_cast<int64_t>(mIdx) * sizeof(VtxModelHeader);
            VtxModelHeader vtxModel{};
            if (!readPod(vtxBytes, mOff, vtxModel) || vtxModel.numLods <= 0) {
                outSub.isBlank = true;
                outBp.subModels.append(std::move(outSub));
                continue;
            }

            const int lodCount = std::min({vtxModel.numLods, maxLodsToBuild, static_cast<int>(lodVertices.size())});
            outSub.lods.reserve(lodCount);

            for (int lodIdx = 0; lodIdx < lodCount; ++lodIdx) {
                const int64_t lodOff = mOff + vtxModel.lodOffset + static_cast<int64_t>(lodIdx) * sizeof(VtxModelLodHeader);
                VtxModelLodHeader vtxLod{};
                if (!readPod(vtxBytes, lodOff, vtxLod)) {
                    break;
                }

                ModelLod outLod;
                outLod.lodIndex = lodIdx;
                outLod.switchPoint = vtxLod.switchPoint;

                const auto& curLodVerts = lodVertices[lodIdx];
                const int meshCount = std::min(vtxLod.numMeshes, static_cast<int>(subDesc.meshes.size()));
                outLod.meshes.reserve(meshCount);

                for (int meIdx = 0; meIdx < meshCount; ++meIdx) {
                    const auto& meshDesc = subDesc.meshes[meIdx];
                    const int64_t meOff = lodOff + vtxLod.meshOffset + static_cast<int64_t>(meIdx) * sizeof(VtxMeshHeader);
                    VtxMeshHeader vtxMesh{};
                    if (!readPod(vtxBytes, meOff, vtxMesh)) {
                        continue;
                    }

                    ModelMesh outMesh;
                    outMesh.materialIndex = meshDesc.materialIndex;

                    QHash<DedupVertexKey, int> dedupMap;
                    QHash<int, int> meshLocalVvdToDedup;

                    auto emitCorner = [&](int globalVvdIdx, int origMeshVertId) -> bool {
                        if (globalVvdIdx < 0 || globalVvdIdx >= curLodVerts.size()) {
                            return false;
                        }
                        const RawVvdVertex& rv = curLodVerts[globalVvdIdx];
                        const DedupVertexKey key = makeDedupKey(rv);
                        auto it = dedupMap.constFind(key);
                        int vertIdx = -1;
                        if (it != dedupMap.constEnd()) {
                            vertIdx = it.value();
                        } else {
                            vertIdx = static_cast<int>(outMesh.vertices.size());
                            ModelVertex mv;
                            mv.pos = rv.pos;
                            mv.numBones = std::clamp(rv.numBones, 0, 3);
                            for (int bi = 0; bi < mv.numBones; ++bi) {
                                mv.boneWeights[bi] = rv.boneWeights[bi];
                                mv.boneIndices[bi] = rv.boneIndices[bi];
                            }
                            outMesh.vertices.append(mv);
                            dedupMap.insert(key, vertIdx);
                        }

                        if (lodIdx == 0 && importFlexes && meshDesc.numFlexes > 0) {
                            meshLocalVvdToDedup.insert(origMeshVertId, vertIdx);
                        }

                        outMesh.indices.append(vertIdx);
                        outMesh.cornerNormals.append(rv.normal);
                        // Flip V coordinate (DirectX top-left -> OpenGL/FBX bottom-left)
                        outMesh.cornerUv0.append({rv.uv0[0], 1.0f - rv.uv0[1]});
                        if (hasUv2) {
                            outMesh.cornerUv1.append({rv.uv1[0], 1.0f - rv.uv1[1]});
                        }
                        return true;
                    };

                    for (int sgIdx = 0; sgIdx < vtxMesh.numStripGroups; ++sgIdx) {
                        const int64_t sgOff = meOff + vtxMesh.stripGroupHeaderOffset
                            + static_cast<int64_t>(sgIdx) * layout.stripGroupSize;
                        VtxStripGroupHeaderBase sg{};
                        if (!readPod(vtxBytes, sgOff, sg)) {
                            continue;
                        }
                        if (sg.numVerts <= 0 || sg.numIndices <= 0 || sg.numStrips <= 0) {
                            continue;
                        }

                        const int64_t vBase = sgOff + sg.vertOffset;
                        const int64_t iBase = sgOff + sg.indexOffset;
                        if (vBase < 0 || vBase + static_cast<int64_t>(sg.numVerts) * static_cast<int64_t>(sizeof(VtxVertex)) > vtxBytes.size()
                            || iBase < 0 || iBase + static_cast<int64_t>(sg.numIndices) * 2 > vtxBytes.size()) {
                            continue;
                        }

                        QVector<int> sgToGlobalVvd(sg.numVerts);
                        QVector<int> sgToOrigMeshVert(sg.numVerts);
                        for (int vi = 0; vi < sg.numVerts; ++vi) {
                            VtxVertex vv{};
                            readPod(vtxBytes, vBase + static_cast<int64_t>(vi) * sizeof(VtxVertex), vv);
                            sgToOrigMeshVert[vi] = static_cast<int>(vv.origMeshVertId);
                            sgToGlobalVvd[vi] = subDesc.vertexOffset + meshDesc.vertexOffset + static_cast<int>(vv.origMeshVertId);
                        }

                        auto readSgIndex = [&](int pos) -> int {
                            uint16_t val = 0;
                            std::memcpy(&val, vtxBytes.data() + iBase + static_cast<int64_t>(pos) * 2, 2);
                            return static_cast<int>(val);
                        };

                        auto emitTriangleCwToCcw = [&](int s0, int s1, int s2) {
                            if (s0 < 0 || s0 >= sg.numVerts || s1 < 0 || s1 >= sg.numVerts || s2 < 0 || s2 >= sg.numVerts) {
                                return;
                            }
                            const int g0 = sgToGlobalVvd[s0];
                            const int g1 = sgToGlobalVvd[s1];
                            const int g2 = sgToGlobalVvd[s2];
                            if (g0 == g1 || g1 == g2 || g2 == g0) {
                                return;
                            }
                            if (g0 < 0 || g0 >= curLodVerts.size()
                                || g1 < 0 || g1 >= curLodVerts.size()
                                || g2 < 0 || g2 >= curLodVerts.size()) {
                                return;
                            }
                            // Reverse CW -> CCW: (i0, i2, i1)
                            emitCorner(g0, sgToOrigMeshVert[s0]);
                            emitCorner(g2, sgToOrigMeshVert[s2]);
                            emitCorner(g1, sgToOrigMeshVert[s1]);
                        };

                        for (int stIdx = 0; stIdx < sg.numStrips; ++stIdx) {
                            const int64_t stOff = sgOff + sg.stripOffset + static_cast<int64_t>(stIdx) * layout.stripSize;
                            VtxStripHeaderBase st{};
                            if (!readPod(vtxBytes, stOff, st)) {
                                continue;
                            }
                            if (st.numIndices < 3 || st.indexOffset < 0 || st.indexOffset + st.numIndices > sg.numIndices) {
                                continue;
                            }

                            // Both 0x00 and 0x01 are TRILIST; 0x02 is TRISTRIP
                            if (st.flags == 0x00 || (st.flags & 0x01)) {
                                for (int k = 0; k + 2 < st.numIndices; k += 3) {
                                    emitTriangleCwToCcw(
                                        readSgIndex(st.indexOffset + k),
                                        readSgIndex(st.indexOffset + k + 1),
                                        readSgIndex(st.indexOffset + k + 2));
                                }
                            } else if (st.flags & 0x02) {
                                for (int k = 0; k + 2 < st.numIndices; ++k) {
                                    int a = readSgIndex(st.indexOffset + k);
                                    int b = readSgIndex(st.indexOffset + k + 1);
                                    int c = readSgIndex(st.indexOffset + k + 2);
                                    if (k & 1) {
                                        std::swap(b, c);
                                    }
                                    emitTriangleCwToCcw(a, b, c);
                                }
                            }
                        }
                    }

                    if (!outMesh.indices.isEmpty()) {
                        if (lodIdx == 0 && importFlexes && meshDesc.numFlexes > 0) {
                            parseMeshFlexes(
                                mdlBytes,
                                meshDesc,
                                meshLocalVvdToDedup,
                                flexDescNames,
                                mdlFlags,
                                vertAnimFixedPointScale,
                                outMesh);
                        }
                        outLod.meshes.append(std::move(outMesh));
                    }
                }

                if (!outLod.meshes.isEmpty()) {
                    outSub.lods.append(std::move(outLod));
                }
            }

            if (outSub.lods.isEmpty()) {
                outSub.isBlank = true;
            }
            outBp.subModels.append(std::move(outSub));
        }

        output.bodyParts.append(std::move(outBp));
    }

    return Core::Result<VvdVtxReadOutput>::success(std::move(output));
}

} // namespace Domain::Model::Internal
