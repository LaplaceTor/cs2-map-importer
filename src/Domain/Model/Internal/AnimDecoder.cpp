#include "Domain/Model/Internal/AnimDecoder.h"
#include "Core/Binary/BinaryReader.h"
#include "Domain/Model/Internal/ModelMath.h"
#include <QHash>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace Domain::Model::Internal {
namespace {

using Core::Binary::readCString;
using Core::Binary::readFixedString;
using Core::Binary::readPod;

float extractAnimValue(QByteArrayView data, int64_t offset, int frame, float scale) noexcept {
    if (offset < 0 || offset + 2 > data.size() || frame < 0) {
        return 0.0f;
    }
    int k = frame;
    int64_t pos = offset;
    constexpr int kMaxRleSteps = 65536;
    for (int step = 0; step < kMaxRleSteps; ++step) {
        if (pos + 2 > data.size()) {
            return 0.0f;
        }
        const uint8_t valid = static_cast<uint8_t>(data[pos]);
        const uint8_t total = static_cast<uint8_t>(data[pos + 1]);
        if (total == 0) {
            return 0.0f;
        }
        if (k < static_cast<int>(total)) {
            int64_t valOff = 0;
            if (static_cast<int>(valid) > k) {
                valOff = pos + static_cast<int64_t>(k + 1) * 2;
            } else {
                if (valid == 0) {
                    return 0.0f;
                }
                valOff = pos + static_cast<int64_t>(valid) * 2;
            }
            int16_t v = 0;
            if (!readPod(data, valOff, v)) {
                return 0.0f;
            }
            return static_cast<float>(v) * scale;
        }
        k -= static_cast<int>(total);
        pos += static_cast<int64_t>(valid + 1) * 2;
    }
    return 0.0f;
}

struct DecodedBoneFrames {
    QVector<std::array<float, 3>> positions;
    QVector<std::array<float, 4>> quats;
};

void decodeRleSection(
    QByteArrayView blockData,
    int64_t sectionOffset,
    int frameStart,
    int frameCount,
    int totalFrames,
    const QVector<ModelBone>& sourceBones,
    QVector<DecodedBoneFrames>& boneFrames)
{
    if (sectionOffset <= 0 || sectionOffset + 4 > blockData.size()) {
        return;
    }
    const int numBones = static_cast<int>(sourceBones.size());
    int64_t p = sectionOffset;
    constexpr int kMaxBonesWalk = 1024;

    for (int iter = 0; iter < kMaxBonesWalk; ++iter) {
        if (p < 0 || p + 4 > blockData.size()) {
            break;
        }
        const uint8_t boneIdx = static_cast<uint8_t>(blockData[p]);
        const uint8_t aflags = static_cast<uint8_t>(blockData[p + 1]);
        int16_t nextOff = 0;
        std::memcpy(&nextOff, blockData.data() + p + 2, 2);

        if (boneIdx == 255 || static_cast<int>(boneIdx) >= numBones) {
            break;
        }

        const ModelBone& b = sourceBones[boneIdx];
        int64_t cur = p + 4;

        enum class ChannelMode : int { None, Raw, Rle, };
        ChannelMode rotMode = ChannelMode::None;
        std::array<float, 4> rawRot{0.0f, 0.0f, 0.0f, 1.0f};
        int64_t rotBase = 0;
        uint16_t rotOffs[3]{0, 0, 0};

        if (aflags & kStudioRleRawRot2) {
            if (cur + 8 > blockData.size()) {
                break;
            }
            rotMode = ChannelMode::Raw;
            rawRot = AnimDecoder::decodeQuat64(reinterpret_cast<const uint8_t*>(blockData.data() + cur));
            cur += 8;
        } else if (aflags & kStudioRleRawRot) {
            if (cur + 6 > blockData.size()) {
                break;
            }
            rotMode = ChannelMode::Raw;
            rawRot = AnimDecoder::decodeQuat48(reinterpret_cast<const uint8_t*>(blockData.data() + cur));
            cur += 6;
        } else if (aflags & kStudioRleAnimRot) {
            if (cur + 6 > blockData.size()) {
                break;
            }
            rotMode = ChannelMode::Rle;
            rotBase = cur;
            std::memcpy(rotOffs, blockData.data() + cur, 6);
            cur += 6;
        }

        ChannelMode posMode = ChannelMode::None;
        std::array<float, 3> rawPos{0.0f, 0.0f, 0.0f};
        int64_t posBase = 0;
        uint16_t posOffs[3]{0, 0, 0};

        if (aflags & kStudioRleRawPos) {
            if (cur + 6 > blockData.size()) {
                break;
            }
            posMode = ChannelMode::Raw;
            rawPos = AnimDecoder::decodeVector48(reinterpret_cast<const uint8_t*>(blockData.data() + cur));
            cur += 6;
        } else if (aflags & kStudioRleAnimPos) {
            if (cur + 6 > blockData.size()) {
                break;
            }
            posMode = ChannelMode::Rle;
            posBase = cur;
            std::memcpy(posOffs, blockData.data() + cur, 6);
            cur += 6;
        }

        const bool isBoneDelta = (aflags & kStudioRleDelta) != 0;
        auto& bf = boneFrames[boneIdx];

        for (int lf = 0; lf < frameCount; ++lf) {
            const int gf = frameStart + lf;
            if (gf >= totalFrames) {
                break;
            }

            if (posMode == ChannelMode::Raw) {
                bf.positions[gf] = rawPos;
            } else if (posMode == ChannelMode::Rle) {
                const float px = posOffs[0] ? extractAnimValue(blockData, posBase + posOffs[0], lf, b.posScale[0]) : 0.0f;
                const float py = posOffs[1] ? extractAnimValue(blockData, posBase + posOffs[1], lf, b.posScale[1]) : 0.0f;
                const float pz = posOffs[2] ? extractAnimValue(blockData, posBase + posOffs[2], lf, b.posScale[2]) : 0.0f;
                if (isBoneDelta) {
                    bf.positions[gf] = {px, py, pz};
                } else {
                    bf.positions[gf] = {b.pos[0] + px, b.pos[1] + py, b.pos[2] + pz};
                }
            }

            if (rotMode == ChannelMode::Raw) {
                bf.quats[gf] = rawRot;
            } else if (rotMode == ChannelMode::Rle) {
                const float rx = rotOffs[0] ? extractAnimValue(blockData, rotBase + rotOffs[0], lf, b.rotScale[0]) : 0.0f;
                const float ry = rotOffs[1] ? extractAnimValue(blockData, rotBase + rotOffs[1], lf, b.rotScale[1]) : 0.0f;
                const float rz = rotOffs[2] ? extractAnimValue(blockData, rotBase + rotOffs[2], lf, b.rotScale[2]) : 0.0f;
                if (isBoneDelta) {
                    bf.quats[gf] = AnimDecoder::eulerXyzRadToQuat(rx, ry, rz);
                } else {
                    bf.quats[gf] = AnimDecoder::eulerXyzRadToQuat(
                        b.eulerRad[0] + rx,
                        b.eulerRad[1] + ry,
                        b.eulerRad[2] + rz);
                }
            }
        }

        if (nextOff <= 0) {
            break;
        }
        p += nextOff;
    }
}

bool decodeSingleAnimDesc(
    QByteArrayView mdlBytes,
    QByteArrayView aniBytes,
    const QVector<StudioAnimBlock>& animBlocks,
    const StudioAnimDesc& animDesc,
    int64_t animDescOffset,
    const QVector<ModelBone>& sourceBones,
    QVector<DecodedBoneFrames>& outBoneFrames,
    QStringList& warnings)
{
    const int numBones = static_cast<int>(sourceBones.size());
    const int numFrames = std::max(1, animDesc.numFrames);
    const bool isDelta = (animDesc.flags & kStudioAnimDelta) != 0;

    outBoneFrames.resize(numBones);
    for (int bi = 0; bi < numBones; ++bi) {
        outBoneFrames[bi].positions.resize(numFrames);
        outBoneFrames[bi].quats.resize(numFrames);
        const std::array<float, 3> defPos = isDelta ? std::array<float, 3>{0.0f, 0.0f, 0.0f} : sourceBones[bi].pos;
        const std::array<float, 4> defQuat = isDelta ? std::array<float, 4>{0.0f, 0.0f, 0.0f, 1.0f} : sourceBones[bi].quat;
        for (int f = 0; f < numFrames; ++f) {
            outBoneFrames[bi].positions[f] = defPos;
            outBoneFrames[bi].quats[f] = defQuat;
        }
    }

    if (animDesc.flags & kStudioAnimAllZeros) {
        return true;
    }

    auto resolveBlock = [&](int animBlock, int animIndex, QByteArrayView& outBuf, int64_t& outOff) -> bool {
        if (animBlock == 0) {
            if (animIndex == 0) {
                return false;
            }
            outBuf = mdlBytes;
            outOff = animDescOffset + animIndex;
            return outOff > 0 && outOff < mdlBytes.size();
        }
        if (aniBytes.isEmpty()) {
            return false;
        }
        if (animBlock < 0 || animBlock >= animBlocks.size()) {
            return false;
        }
        const auto& blk = animBlocks[animBlock];
        outBuf = aniBytes;
        outOff = static_cast<int64_t>(blk.dataStart) + static_cast<int64_t>(animIndex);
        return outOff > 0 && outOff < aniBytes.size();
    };

    if (animDesc.sectionFrames > 0 && animDesc.sectionIndex != 0) {
        const int numSections = (numFrames - 1) / animDesc.sectionFrames + 2;
        bool anySectionMissingAni = false;
        for (int si = 0; si < numSections; ++si) {
            const int64_t secHdrOff = animDescOffset + animDesc.sectionIndex + static_cast<int64_t>(si) * sizeof(StudioAnimSection);
            StudioAnimSection sec{};
            if (!readPod(mdlBytes, secHdrOff, sec)) {
                break;
            }
            const int f0 = si * animDesc.sectionFrames;
            const int fc = std::min(animDesc.sectionFrames, numFrames - f0);
            if (fc <= 0) {
                break;
            }
            QByteArrayView buf;
            int64_t off = 0;
            if (resolveBlock(sec.animBlock, sec.animIndex, buf, off)) {
                decodeRleSection(buf, off, f0, fc, numFrames, sourceBones, outBoneFrames);
            } else if (sec.animBlock > 0 && aniBytes.isEmpty()) {
                anySectionMissingAni = true;
            }
        }
        if (anySectionMissingAni) {
            const QString animName = readCString(mdlBytes, animDescOffset + animDesc.szNameIndex);
            warnings.append(QStringLiteral("Animation '%1' references external .ani block which was not provided.").arg(animName));
            return false;
        }
    } else {
        QByteArrayView buf;
        int64_t off = 0;
        if (resolveBlock(animDesc.animBlock, animDesc.animIndex, buf, off)) {
            decodeRleSection(buf, off, 0, numFrames, numFrames, sourceBones, outBoneFrames);
        } else if (animDesc.animBlock > 0 && aniBytes.isEmpty()) {
            const QString animName = readCString(mdlBytes, animDescOffset + animDesc.szNameIndex);
            warnings.append(QStringLiteral("Animation '%1' references external .ani block which was not provided.").arg(animName));
            return false;
        }
    }

    return true;
}

QVector<ModelAnimTrack> convertFramesToTracks(
    const QVector<DecodedBoneFrames>& boneFrames,
    const QVector<ModelBone>& sourceBones,
    const QVector<ModelBone>* targetSkeleton,
    const QHash<QString, int>& targetBoneLookup)
{
    QVector<ModelAnimTrack> tracks;
    const int numBones = static_cast<int>(sourceBones.size());
    tracks.reserve(numBones);

    for (int bi = 0; bi < numBones; ++bi) {
        int outBoneIdx = bi;
        QString outBoneName = sourceBones[bi].name;
        if (targetSkeleton != nullptr) {
            const auto it = targetBoneLookup.constFind(sourceBones[bi].name.toLower());
            if (it == targetBoneLookup.constEnd()) {
                continue;
            }
            outBoneIdx = it.value();
            outBoneName = (*targetSkeleton)[outBoneIdx].name;
        }

        const auto& bf = boneFrames[bi];
        const int nf = static_cast<int>(bf.quats.size());
        ModelAnimTrack track;
        track.boneIndex = outBoneIdx;
        track.boneName = outBoneName;
        track.positions = bf.positions;
        track.eulerXyzDeg.resize(nf);

        std::array<float, 4> prevQ{0.0f, 0.0f, 0.0f, 1.0f};
        std::array<float, 3> prevEuler{0.0f, 0.0f, 0.0f};
        for (int f = 0; f < nf; ++f) {
            std::array<float, 4> q = bf.quats[f];
            if (f > 0) {
                const float dot = q[0] * prevQ[0] + q[1] * prevQ[1] + q[2] * prevQ[2] + q[3] * prevQ[3];
                if (dot < 0.0f) {
                    q = {-q[0], -q[1], -q[2], -q[3]};
                }
            }
            prevQ = q;

            std::array<float, 3> euler = AnimDecoder::quatToEulerXyzDeg(q);
            if (f > 0) {
                euler = unwrapEulerDeg(prevEuler, euler);
            }
            prevEuler = euler;
            track.eulerXyzDeg[f] = euler;
        }

        tracks.append(std::move(track));
    }

    return tracks;
}

} // namespace

float AnimDecoder::decodeFloat16(uint16_t bits) noexcept {
    return Core::Binary::decodeFloat16(bits);
}

std::array<float, 4> AnimDecoder::decodeQuat48(const uint8_t* raw6) noexcept {
    uint16_t x16 = 0, y16 = 0, z16 = 0;
    std::memcpy(&x16, raw6 + 0, 2);
    std::memcpy(&y16, raw6 + 2, 2);
    std::memcpy(&z16, raw6 + 4, 2);

    const float x = (static_cast<int>(x16) - 32768) / 32768.0f;
    const float y = (static_cast<int>(y16) - 32768) / 32768.0f;
    const float z = (static_cast<int>(z16 & 0x7FFFu) - 16384) / 16384.0f;
    const bool wNeg = ((z16 >> 15) & 1u) != 0;
    const float w2 = std::max(0.0f, 1.0f - x * x - y * y - z * z);
    float w = std::sqrt(w2);
    if (wNeg) {
        w = -w;
    }
    return {x, y, z, w};
}

std::array<float, 4> AnimDecoder::decodeQuat64(const uint8_t* raw8) noexcept {
    uint64_t val = 0;
    std::memcpy(&val, raw8, 8);

    const double x = (static_cast<double>(val & 0x1FFFFFULL) - 1048576.0) / 1048576.5;
    const double y = (static_cast<double>((val >> 21) & 0x1FFFFFULL) - 1048576.0) / 1048576.5;
    const double z = (static_cast<double>((val >> 42) & 0x1FFFFFULL) - 1048576.0) / 1048576.5;
    const bool wNeg = ((val >> 63) & 1ULL) != 0;
    const double w2 = std::max(0.0, 1.0 - x * x - y * y - z * z);
    double w = std::sqrt(w2);
    if (wNeg) {
        w = -w;
    }
    return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z), static_cast<float>(w)};
}

std::array<float, 3> AnimDecoder::decodeVector48(const uint8_t* raw6) noexcept {
    uint16_t a = 0, b = 0, c = 0;
    std::memcpy(&a, raw6 + 0, 2);
    std::memcpy(&b, raw6 + 2, 2);
    std::memcpy(&c, raw6 + 4, 2);
    return {decodeFloat16(a), decodeFloat16(b), decodeFloat16(c)};
}

std::array<float, 4> AnimDecoder::eulerXyzRadToQuat(float rx, float ry, float rz) noexcept {
    const Quatd q = Internal::eulerXyzRadToQuat(rx, ry, rz);
    return {static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(q.z), static_cast<float>(q.w)};
}

std::array<float, 3> AnimDecoder::quatToEulerXyzDeg(const std::array<float, 4>& q) noexcept {
    return Internal::quatToEulerXyzDeg(q);
}

std::array<float, 3> AnimDecoder::mat3x4ToEulerXyzDeg(const float m[12]) noexcept {
    const Mat3 rot{{
        {m[0], m[1], m[2]},
        {m[4], m[5], m[6]},
        {m[8], m[9], m[10]},
    }};
    const auto deg = Internal::mat3ToEulerXyzDeg(rot);
    return {static_cast<float>(deg[0]), static_cast<float>(deg[1]), static_cast<float>(deg[2])};
}

QVector<ModelSequence> AnimDecoder::decodeSequences(
    QByteArrayView mdlBytes,
    QByteArrayView aniBytes,
    const StudioHdr& hdr,
    const QVector<ModelBone>& sourceBones,
    const QVector<ModelBone>* targetSkeleton,
    bool markFromIncludeModel,
    QStringList& warnings,
    const Core::Async::CancellationToken& token)
{
    QVector<ModelSequence> sequences;
    if (sourceBones.isEmpty() || token.isCancelled()) {
        return sequences;
    }

    QVector<StudioAnimBlock> animBlocks;
    if (hdr.numAnimBlocks > 0 && hdr.animBlockIndex > 0) {
        animBlocks.reserve(hdr.numAnimBlocks);
        for (int i = 0; i < hdr.numAnimBlocks; ++i) {
            StudioAnimBlock blk{};
            if (!readPod(mdlBytes, static_cast<int64_t>(hdr.animBlockIndex) + static_cast<int64_t>(i) * sizeof(StudioAnimBlock), blk)) {
                break;
            }
            animBlocks.append(blk);
        }
    }

    QVector<StudioAnimDesc> localAnims;
    QVector<int64_t> localAnimOffsets;
    if (hdr.numLocalAnim > 0 && hdr.localAnimIndex > 0) {
        localAnims.reserve(hdr.numLocalAnim);
        localAnimOffsets.reserve(hdr.numLocalAnim);
        for (int ai = 0; ai < hdr.numLocalAnim; ++ai) {
            const int64_t ao = static_cast<int64_t>(hdr.localAnimIndex) + static_cast<int64_t>(ai) * sizeof(StudioAnimDesc);
            StudioAnimDesc ad{};
            if (!readPod(mdlBytes, ao, ad)) {
                break;
            }
            localAnims.append(ad);
            localAnimOffsets.append(ao);
        }
    }

    QHash<QString, int> targetBoneLookup;
    if (targetSkeleton != nullptr) {
        targetBoneLookup.reserve(targetSkeleton->size());
        for (int i = 0; i < targetSkeleton->size(); ++i) {
            targetBoneLookup.insert((*targetSkeleton)[i].name.toLower(), i);
        }
    }

    // Prefer decoding via local sequences (carries activity names, flags, and events)
    if (hdr.numLocalSeq > 0 && hdr.localSeqIndex > 0) {
        sequences.reserve(hdr.numLocalSeq);
        for (int si = 0; si < hdr.numLocalSeq; ++si) {
            if (token.isCancelled()) {
                return sequences;
            }
            const int64_t so = static_cast<int64_t>(hdr.localSeqIndex) + static_cast<int64_t>(si) * sizeof(StudioSeqDesc);
            StudioSeqDesc seq{};
            if (!readPod(mdlBytes, so, seq)) {
                break;
            }

            const QString seqName = readCString(mdlBytes, so + seq.szLabelIndex);
            const QString actName = readCString(mdlBytes, so + seq.szActivityNameIndex);

            int16_t primaryAnimIdx = -1;
            if (seq.animIndexIndex != 0 && seq.groupSize[0] > 0 && seq.groupSize[1] > 0) {
                readPod(mdlBytes, so + seq.animIndexIndex, primaryAnimIdx);
            }
            if (primaryAnimIdx < 0 || primaryAnimIdx >= localAnims.size()) {
                continue;
            }

            const auto& ad = localAnims[primaryAnimIdx];
            const int64_t ao = localAnimOffsets[primaryAnimIdx];

            QVector<DecodedBoneFrames> boneFrames;
            if (!decodeSingleAnimDesc(mdlBytes, aniBytes, animBlocks, ad, ao, sourceBones, boneFrames, warnings)) {
                continue;
            }

            ModelSequence outSeq;
            outSeq.name = seqName.isEmpty() ? readCString(mdlBytes, ao + ad.szNameIndex) : seqName;
            outSeq.activityName = actName;
            outSeq.activityWeight = seq.actWeight;
            outSeq.fps = ad.fps > 0.0f ? ad.fps : 30.0f;
            outSeq.numFrames = std::max(1, ad.numFrames);
            outSeq.flags = seq.flags | ad.flags;
            outSeq.isLooping = (outSeq.flags & kStudioAnimLooping) != 0;
            outSeq.isDelta = (outSeq.flags & kStudioAnimDelta) != 0;
            outSeq.fromIncludeModel = markFromIncludeModel;
            outSeq.tracks = convertFramesToTracks(boneFrames, sourceBones, targetSkeleton, targetBoneLookup);

            if (seq.numEvents > 0 && seq.eventIndex != 0) {
                outSeq.events.reserve(seq.numEvents);
                for (int ei = 0; ei < seq.numEvents; ++ei) {
                    const int64_t eo = so + seq.eventIndex + static_cast<int64_t>(ei) * sizeof(StudioEvent);
                    StudioEvent ev{};
                    if (!readPod(mdlBytes, eo, ev)) {
                        break;
                    }
                    ModelAnimEvent outEv;
                    outEv.cycle = ev.cycle;
                    outEv.frame = static_cast<int>(std::lround(ev.cycle * static_cast<float>(std::max(0, outSeq.numFrames - 1))));
                    if ((ev.type & kNewEventStyle) != 0 && ev.szEventIndex != 0) {
                        outEv.eventName = readCString(mdlBytes, eo + ev.szEventIndex);
                    } else {
                        outEv.eventName = QString::number(ev.event);
                    }
                    outEv.options = readFixedString(ev.options, sizeof(ev.options));
                    outSeq.events.append(std::move(outEv));
                }
            }

            sequences.append(std::move(outSeq));
        }
    } else if (!localAnims.isEmpty()) {
        // Fallback: export local animations directly if no sequence descriptors exist
        sequences.reserve(localAnims.size());
        for (int ai = 0; ai < localAnims.size(); ++ai) {
            if (token.isCancelled()) {
                return sequences;
            }
            const auto& ad = localAnims[ai];
            const int64_t ao = localAnimOffsets[ai];
            QVector<DecodedBoneFrames> boneFrames;
            if (!decodeSingleAnimDesc(mdlBytes, aniBytes, animBlocks, ad, ao, sourceBones, boneFrames, warnings)) {
                continue;
            }

            ModelSequence outSeq;
            outSeq.name = readCString(mdlBytes, ao + ad.szNameIndex);
            outSeq.fps = ad.fps > 0.0f ? ad.fps : 30.0f;
            outSeq.numFrames = std::max(1, ad.numFrames);
            outSeq.flags = ad.flags;
            outSeq.isLooping = (ad.flags & kStudioAnimLooping) != 0;
            outSeq.isDelta = (ad.flags & kStudioAnimDelta) != 0;
            outSeq.fromIncludeModel = markFromIncludeModel;
            outSeq.tracks = convertFramesToTracks(boneFrames, sourceBones, targetSkeleton, targetBoneLookup);
            sequences.append(std::move(outSeq));
        }
    }

    return sequences;
}

} // namespace Domain::Model::Internal
