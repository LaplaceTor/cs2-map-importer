#include "Domain/Model/Source1ModelParser.h"
#include "Domain/Model/Internal/AnimDecoder.h"
#include "Domain/Model/Internal/MdlStructs.h"
#include "Domain/Model/Internal/PhyReader.h"
#include "Domain/Model/Internal/VvdVtxReader.h"
#include <QCoreApplication>
#include <algorithm>
#include <cstring>

namespace Domain::Model {
namespace {

using namespace Internal;

template <typename T>
bool readPod(QByteArrayView bytes, int64_t offset, T& out) noexcept {
    if (offset < 0 || offset + static_cast<int64_t>(sizeof(T)) > bytes.size()) {
        return false;
    }
    std::memcpy(&out, bytes.data() + offset, sizeof(T));
    return true;
}

QString readCString(QByteArrayView bytes, int64_t offset) {
    if (offset <= 0 || offset >= bytes.size()) {
        return {};
    }
    const char* start = bytes.data() + offset;
    const int64_t maxLen = bytes.size() - offset;
    const void* nul = std::memchr(start, '\0', static_cast<size_t>(maxLen));
    const int64_t len = nul ? (static_cast<const char*>(nul) - start) : maxLen;
    return QString::fromUtf8(start, static_cast<qsizetype>(len));
}

QString readFixedString(const char* buf, size_t maxLen) {
    const void* nul = std::memchr(buf, '\0', maxLen);
    const size_t len = nul ? static_cast<size_t>(static_cast<const char*>(nul) - buf) : maxLen;
    return QString::fromUtf8(buf, static_cast<qsizetype>(len));
}

QString normalizeCanonicalModelPath(QString raw) {
    raw.replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (raw.startsWith(QLatin1Char('/'))) {
        raw.remove(0, 1);
    }
    raw = raw.trimmed().toLower();
    if (!raw.isEmpty() && !raw.startsWith(QLatin1String("models/"))) {
        raw.prepend(QLatin1String("models/"));
    }
    return raw;
}

Core::Result<StudioHdr> readAndValidateMdlHeader(QByteArrayView mdlBytes) {
    StudioHdr hdr{};
    if (!readPod(mdlBytes, 0, hdr)) {
        return Core::Result<StudioHdr>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Source1ModelParser", "MDL buffer is too small to contain a valid header."),
            QStringLiteral("size=%1 expected>=%2").arg(mdlBytes.size()).arg(sizeof(StudioHdr)));
    }
    if (hdr.id != kMdlMagic) {
        return Core::Result<StudioHdr>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("Source1ModelParser", "Invalid MDL file magic (expected IDST)."),
            QStringLiteral("magic=0x%1").arg(hdr.id, 8, 16, QLatin1Char('0')));
    }
    if (hdr.version < kMdlMinVersion || hdr.version > kMdlMaxVersion) {
        return Core::Result<StudioHdr>::failure(
            Core::Error::ErrorCode::NotSupported,
            QCoreApplication::translate("Source1ModelParser", "Unsupported Source 1 MDL version %1 (supported: 44-49).").arg(hdr.version),
            QStringLiteral("version=%1").arg(hdr.version));
    }
    return Core::Result<StudioHdr>::success(hdr);
}

QString extractCanonicalName(QByteArrayView mdlBytes, const StudioHdr& hdr) {
    QString rawName = readFixedString(hdr.name, sizeof(hdr.name));
    if (hdr.studioHdr2Index > 0) {
        StudioHdr2 hdr2{};
        if (readPod(mdlBytes, hdr.studioHdr2Index, hdr2) && hdr2.szNameIndex != 0) {
            const QString overrideName = readCString(mdlBytes, static_cast<int64_t>(hdr.studioHdr2Index) + hdr2.szNameIndex);
            if (!overrideName.isEmpty()) {
                rawName = overrideName;
            }
        }
    }
    return normalizeCanonicalModelPath(rawName);
}

void parseBonesAndJiggles(
    QByteArrayView mdlBytes,
    const StudioHdr& hdr,
    bool preserveAllBones,
    QVector<ModelBone>& outBones,
    QVector<ModelJiggleBone>& outJiggles)
{
    if (hdr.numBones <= 0 || hdr.boneIndex <= 0) {
        return;
    }
    outBones.reserve(hdr.numBones);
    for (int i = 0; i < hdr.numBones; ++i) {
        const int64_t bo = static_cast<int64_t>(hdr.boneIndex) + static_cast<int64_t>(i) * sizeof(StudioBone);
        StudioBone sb{};
        if (!readPod(mdlBytes, bo, sb)) {
            break;
        }
        ModelBone bone;
        bone.name = readCString(mdlBytes, bo + sb.szNameIndex);
        bone.parentIndex = sb.parent;
        bone.pos = {sb.pos[0], sb.pos[1], sb.pos[2]};
        bone.quat = {sb.quat[0], sb.quat[1], sb.quat[2], sb.quat[3]};
        bone.eulerRad = {sb.rot[0], sb.rot[1], sb.rot[2]};
        bone.posScale = {sb.posScale[0], sb.posScale[1], sb.posScale[2]};
        bone.rotScale = {sb.rotScale[0], sb.rotScale[1], sb.rotScale[2]};
        std::copy(std::begin(sb.poseToBone), std::end(sb.poseToBone), bone.poseToBone.begin());
        bone.flags = sb.flags;
        bone.doNotDiscard = preserveAllBones;
        outBones.append(bone);

        if (sb.procType == kStudioProcJiggle && sb.procIndex != 0) {
            StudioJiggleBone sj{};
            if (readPod(mdlBytes, bo + sb.procIndex, sj)) {
                ModelJiggleBone jb;
                jb.boneName = bone.name;
                jb.boneIndex = i;
                jb.flags = sj.flags;
                jb.length = sj.length;
                jb.tipMass = sj.tipMass;
                jb.yawStiffness = sj.yawStiffness;
                jb.yawDamping = sj.yawDamping;
                jb.pitchStiffness = sj.pitchStiffness;
                jb.pitchDamping = sj.pitchDamping;
                jb.alongStiffness = sj.alongStiffness;
                jb.alongDamping = sj.alongDamping;
                jb.angleLimit = sj.angleLimit;
                jb.minYaw = sj.minYaw;
                jb.maxYaw = sj.maxYaw;
                jb.yawFriction = sj.yawFriction;
                jb.yawBounce = sj.yawBounce;
                jb.minPitch = sj.minPitch;
                jb.maxPitch = sj.maxPitch;
                jb.pitchFriction = sj.pitchFriction;
                jb.pitchBounce = sj.pitchBounce;
                jb.baseMass = sj.baseMass;
                jb.baseStiffness = sj.baseStiffness;
                jb.baseDamping = sj.baseDamping;
                jb.baseMinLeft = sj.baseMinLeft;
                jb.baseMaxLeft = sj.baseMaxLeft;
                jb.baseLeftFriction = sj.baseLeftFriction;
                jb.baseMinUp = sj.baseMinUp;
                jb.baseMaxUp = sj.baseMaxUp;
                jb.baseUpFriction = sj.baseUpFriction;
                jb.baseMinForward = sj.baseMinForward;
                jb.baseMaxForward = sj.baseMaxForward;
                jb.baseForwardFriction = sj.baseForwardFriction;
                outJiggles.append(std::move(jb));
            }
        }
    }
}

} // namespace

Core::Result<QString> Source1ModelParser::probeCanonicalModelPath(QByteArrayView mdlBytes) {
    const auto hdrRes = readAndValidateMdlHeader(mdlBytes);
    if (hdrRes.isFailure()) {
        return Core::Result<QString>::failure(hdrRes.error());
    }
    return Core::Result<QString>::success(extractCanonicalName(mdlBytes, hdrRes.value()));
}

Core::Result<ModelAsset> Source1ModelParser::parse(
    const RawModelInputs& inputs,
    const ModelConvertConfig& config,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<ModelAsset>::cancelled();
    }

    const auto hdrRes = readAndValidateMdlHeader(inputs.mdlBytes);
    if (hdrRes.isFailure()) {
        return Core::Result<ModelAsset>::failure(hdrRes.error());
    }
    const StudioHdr& hdr = hdrRes.value();

    ModelAsset asset;
    asset.canonicalModelPath = extractCanonicalName(inputs.mdlBytes, hdr);
    asset.mdlVersion = hdr.version;
    asset.flags = hdr.flags;
    asset.isStaticProp = (hdr.flags & kStudioHdrFlagsStaticProp) != 0;
    asset.hullMin = {hdr.hullMin[0], hdr.hullMin[1], hdr.hullMin[2]};
    asset.hullMax = {hdr.hullMax[0], hdr.hullMax[1], hdr.hullMax[2]};
    asset.viewBbMin = {hdr.viewBbMin[0], hdr.viewBbMin[1], hdr.viewBbMin[2]};
    asset.viewBbMax = {hdr.viewBbMax[0], hdr.viewBbMax[1], hdr.viewBbMax[2]};

    if (hdr.surfacePropIndex > 0) {
        asset.surfaceProp = readCString(inputs.mdlBytes, hdr.surfacePropIndex);
    }
    if (hdr.keyValueSize > 0 && hdr.keyValueIndex > 0
        && static_cast<int64_t>(hdr.keyValueIndex) + hdr.keyValueSize <= inputs.mdlBytes.size()) {
        const char* start = inputs.mdlBytes.data() + hdr.keyValueIndex;
        const void* nul = std::memchr(start, '\0', static_cast<size_t>(hdr.keyValueSize));
        const int64_t len = nul ? (static_cast<const char*>(nul) - start) : hdr.keyValueSize;
        asset.keyValuesText = QString::fromUtf8(start, static_cast<qsizetype>(len));
    }

    // Bones & JiggleBones
    parseBonesAndJiggles(inputs.mdlBytes, hdr, config.preserveAllBones, asset.bones, asset.jiggleBones);
    if (!asset.bones.isEmpty()) {
        asset.primaryRootBoneName = asset.bones[0].name;
    }

    // Textures, $cdmaterials, and SkinFamilies
    if (hdr.numTextures > 0 && hdr.textureIndex > 0) {
        asset.textures.reserve(hdr.numTextures);
        for (int i = 0; i < hdr.numTextures; ++i) {
            const int64_t to = static_cast<int64_t>(hdr.textureIndex) + static_cast<int64_t>(i) * sizeof(StudioTexture);
            StudioTexture st{};
            if (!readPod(inputs.mdlBytes, to, st)) {
                break;
            }
            QString texName = readCString(inputs.mdlBytes, to + st.szNameIndex);
            texName.replace(QLatin1Char('\\'), QLatin1Char('/'));
            asset.textures.append(std::move(texName));
        }
    }

    if (hdr.numCdTextures > 0 && hdr.cdTextureIndex > 0) {
        asset.cdMaterials.reserve(hdr.numCdTextures);
        for (int i = 0; i < hdr.numCdTextures; ++i) {
            int32_t cdOff = 0;
            if (!readPod(inputs.mdlBytes, static_cast<int64_t>(hdr.cdTextureIndex) + static_cast<int64_t>(i) * 4, cdOff)) {
                break;
            }
            QString cd = readCString(inputs.mdlBytes, cdOff);
            cd.replace(QLatin1Char('\\'), QLatin1Char('/'));
            asset.cdMaterials.append(std::move(cd));
        }
    }

    if (hdr.numSkinFamilies > 0 && hdr.numSkinRef > 0 && hdr.skinIndex > 0) {
        asset.skinFamilies.reserve(hdr.numSkinFamilies);
        for (int f = 0; f < hdr.numSkinFamilies; ++f) {
            QVector<int> family;
            family.reserve(hdr.numSkinRef);
            const int64_t rowOff = static_cast<int64_t>(hdr.skinIndex)
                + static_cast<int64_t>(f) * static_cast<int64_t>(hdr.numSkinRef) * 2;
            for (int r = 0; r < hdr.numSkinRef; ++r) {
                int16_t texIdx = 0;
                if (!readPod(inputs.mdlBytes, rowOff + static_cast<int64_t>(r) * 2, texIdx)) {
                    break;
                }
                family.append(static_cast<int>(texIdx));
            }
            asset.skinFamilies.append(std::move(family));
        }
    }

    // $includemodel paths
    if (hdr.numIncludeModels > 0 && hdr.includeModelIndex > 0) {
        asset.includeModelPaths.reserve(hdr.numIncludeModels);
        for (int i = 0; i < hdr.numIncludeModels; ++i) {
            const int64_t go = static_cast<int64_t>(hdr.includeModelIndex) + static_cast<int64_t>(i) * sizeof(StudioModelGroup);
            StudioModelGroup grp{};
            if (!readPod(inputs.mdlBytes, go, grp)) {
                break;
            }
            QString incPath = readCString(inputs.mdlBytes, go + grp.szNameIndex);
            if (!incPath.isEmpty()) {
                asset.includeModelPaths.append(normalizeCanonicalModelPath(incPath));
            }
        }
    }

    // Attachments
    if (hdr.numLocalAttachments > 0 && hdr.localAttachmentIndex > 0) {
        asset.attachments.reserve(hdr.numLocalAttachments);
        for (int i = 0; i < hdr.numLocalAttachments; ++i) {
            const int64_t ao = static_cast<int64_t>(hdr.localAttachmentIndex) + static_cast<int64_t>(i) * sizeof(StudioAttachment);
            StudioAttachment sa{};
            if (!readPod(inputs.mdlBytes, ao, sa)) {
                break;
            }
            ModelAttachment att;
            att.name = readCString(inputs.mdlBytes, ao + sa.szNameIndex);
            att.parentBoneIndex = sa.localBone;
            if (sa.localBone >= 0 && sa.localBone < asset.bones.size()) {
                att.parentBoneName = asset.bones[sa.localBone].name;
            }
            att.relativeOrigin = {sa.local[3], sa.local[7], sa.local[11]};
            att.relativeAnglesDeg = AnimDecoder::mat3x4ToEulerXyzDeg(sa.local);
            att.ignoreRotation = (sa.flags & 0x00020000u) != 0; // ATTACHMENT_FLAG_WORLD_ALIGN
            asset.attachments.append(std::move(att));
        }
    }

    // HitboxSets
    if (hdr.numHitboxSets > 0 && hdr.hitboxSetIndex > 0) {
        asset.hitboxSets.reserve(hdr.numHitboxSets);
        for (int si = 0; si < hdr.numHitboxSets; ++si) {
            const int64_t so = static_cast<int64_t>(hdr.hitboxSetIndex) + static_cast<int64_t>(si) * sizeof(StudioHitboxSet);
            StudioHitboxSet shs{};
            if (!readPod(inputs.mdlBytes, so, shs)) {
                break;
            }
            ModelHitboxSet set;
            set.name = readCString(inputs.mdlBytes, so + shs.szNameIndex);
            set.hitboxes.reserve(std::max(0, shs.numHitboxes));
            for (int hi = 0; hi < shs.numHitboxes; ++hi) {
                const int64_t ho = so + shs.hitboxIndex + static_cast<int64_t>(hi) * sizeof(StudioBbox);
                StudioBbox box{};
                if (!readPod(inputs.mdlBytes, ho, box)) {
                    break;
                }
                ModelHitbox hb;
                hb.boneIndex = box.bone;
                if (box.bone >= 0 && box.bone < asset.bones.size()) {
                    hb.boneName = asset.bones[box.bone].name;
                }
                hb.name = (box.szHitboxNameIndex != 0) ? readCString(inputs.mdlBytes, ho + box.szHitboxNameIndex) : QString();
                hb.group = box.group;
                hb.mins = {box.bbMin[0], box.bbMin[1], box.bbMin[2]};
                hb.maxs = {box.bbMax[0], box.bbMax[1], box.bbMax[2]};
                set.hitboxes.append(std::move(hb));
            }
            asset.hitboxSets.append(std::move(set));
        }
    }

    // FlexDesc names
    QStringList flexDescNames;
    if (hdr.numFlexDesc > 0 && hdr.flexDescIndex > 0) {
        flexDescNames.reserve(hdr.numFlexDesc);
        for (int i = 0; i < hdr.numFlexDesc; ++i) {
            const int64_t fo = static_cast<int64_t>(hdr.flexDescIndex) + static_cast<int64_t>(i) * sizeof(StudioFlexDesc);
            StudioFlexDesc fd{};
            if (!readPod(inputs.mdlBytes, fo, fd)) {
                break;
            }
            flexDescNames.append(readCString(inputs.mdlBytes, fo + fd.szFacsIndex));
        }
    }

    // BodyPart / Model / Mesh descriptors
    QVector<MdlBodyPartDescriptor> bodyPartDescs;
    if (hdr.numBodyParts > 0 && hdr.bodyPartIndex > 0) {
        bodyPartDescs.reserve(hdr.numBodyParts);
        for (int bpIdx = 0; bpIdx < hdr.numBodyParts; ++bpIdx) {
            const int64_t bpo = static_cast<int64_t>(hdr.bodyPartIndex) + static_cast<int64_t>(bpIdx) * sizeof(StudioBodyPart);
            StudioBodyPart sbp{};
            if (!readPod(inputs.mdlBytes, bpo, sbp)) {
                break;
            }
            MdlBodyPartDescriptor bpDesc;
            bpDesc.name = readCString(inputs.mdlBytes, bpo + sbp.szNameIndex);
            bpDesc.base = sbp.base;
            bpDesc.subModels.reserve(std::max(0, sbp.numModels));
            for (int mIdx = 0; mIdx < sbp.numModels; ++mIdx) {
                const int64_t mo = bpo + sbp.modelIndex + static_cast<int64_t>(mIdx) * sizeof(StudioModel);
                StudioModel sm{};
                if (!readPod(inputs.mdlBytes, mo, sm)) {
                    break;
                }
                MdlSubModelDescriptor subDesc;
                subDesc.name = readFixedString(sm.name, sizeof(sm.name));
                subDesc.numVertices = sm.numVertices;
                subDesc.vertexOffset = sm.vertexIndex / static_cast<int>(sizeof(VvdVertex));
                subDesc.meshes.reserve(std::max(0, sm.numMeshes));
                for (int meIdx = 0; meIdx < sm.numMeshes; ++meIdx) {
                    const int64_t meo = mo + sm.meshIndex + static_cast<int64_t>(meIdx) * sizeof(StudioMesh);
                    StudioMesh sme{};
                    if (!readPod(inputs.mdlBytes, meo, sme)) {
                        break;
                    }
                    MdlMeshDescriptor meshDesc;
                    meshDesc.materialIndex = sme.material;
                    meshDesc.numVertices = sme.numVertices;
                    meshDesc.vertexOffset = sme.vertexOffset;
                    meshDesc.numFlexes = sme.numFlexes;
                    meshDesc.flexIndex = sme.flexIndex;
                    meshDesc.mdlMeshByteOffset = meo;
                    subDesc.meshes.append(meshDesc);
                }
                bpDesc.subModels.append(std::move(subDesc));
            }
            bodyPartDescs.append(std::move(bpDesc));
        }
    }

    if (token.isCancelled()) {
        return Core::Result<ModelAsset>::cancelled();
    }

    // Geometry (.vvd + .dx90.vtx)
    if (!inputs.vvdBytes.isEmpty() && !inputs.vtxBytes.isEmpty()) {
        auto geomRes = VvdVtxReader::read(
            inputs.mdlBytes,
            inputs.vvdBytes,
            inputs.vtxBytes,
            bodyPartDescs,
            flexDescNames,
            hdr.flags,
            hdr.vertAnimFixedPointScale,
            config.importAllLods,
            config.importAnimations,
            token);
        if (geomRes.isCancelled()) {
            return Core::Result<ModelAsset>::cancelled();
        }
        if (geomRes.isFailure()) {
            return Core::Result<ModelAsset>::failure(geomRes.error());
        }
        auto geom = std::move(geomRes.value());
        asset.bodyParts = std::move(geom.bodyParts);
        asset.hasUv2 = geom.hasUv2;
        asset.warnings.append(geom.warnings);
    } else if (!bodyPartDescs.isEmpty()) {
        bool hasAnyVerts = false;
        for (const auto& bp : bodyPartDescs) {
            for (const auto& sub : bp.subModels) {
                if (sub.numVertices > 0) {
                    hasAnyVerts = true;
                    break;
                }
            }
        }
        if (hasAnyVerts) {
            asset.warnings.append(QStringLiteral("Missing .vvd or .dx90.vtx companion file; geometry skipped."));
        }
    }

    if (token.isCancelled()) {
        return Core::Result<ModelAsset>::cancelled();
    }

    // Animations (.mdl + optional .ani)
    if (config.importAnimations) {
        asset.sequences = AnimDecoder::decodeSequences(
            inputs.mdlBytes,
            inputs.aniBytes,
            hdr,
            asset.bones,
            nullptr,
            false,
            asset.warnings,
            token);
    }

    if (token.isCancelled()) {
        return Core::Result<ModelAsset>::cancelled();
    }

    // Physics (.phy)
    if (config.importPhysics && !inputs.phyBytes.isEmpty()) {
        auto phyRes = PhyReader::read(inputs.phyBytes, asset.bones, asset.warnings, token);
        if (phyRes.isCancelled()) {
            return Core::Result<ModelAsset>::cancelled();
        }
        if (phyRes.isSuccess()) {
            asset.physics = std::move(phyRes.value());
        } else {
            asset.warnings.append(QStringLiteral("Physics (.phy) parsing failed: %1").arg(phyRes.message()));
        }
    }

    return Core::Result<ModelAsset>::success(std::move(asset));
}

Core::Result<QVector<ModelSequence>> Source1ModelParser::parseExternalIncludeAnimations(
    QByteArrayView includeMdlBytes,
    QByteArrayView includeAniBytes,
    const QVector<ModelBone>& targetSkeleton,
    const Core::Async::CancellationToken& token)
{
    if (token.isCancelled()) {
        return Core::Result<QVector<ModelSequence>>::cancelled();
    }

    const auto hdrRes = readAndValidateMdlHeader(includeMdlBytes);
    if (hdrRes.isFailure()) {
        return Core::Result<QVector<ModelSequence>>::failure(hdrRes.error());
    }
    const StudioHdr& hdr = hdrRes.value();

    QVector<ModelBone> sourceBones;
    QVector<ModelJiggleBone> unusedJiggles;
    parseBonesAndJiggles(includeMdlBytes, hdr, false, sourceBones, unusedJiggles);

    QStringList warnings;
    QVector<ModelSequence> sequences = AnimDecoder::decodeSequences(
        includeMdlBytes,
        includeAniBytes,
        hdr,
        sourceBones,
        &targetSkeleton,
        true,
        warnings,
        token);

    if (token.isCancelled()) {
        return Core::Result<QVector<ModelSequence>>::cancelled();
    }

    return Core::Result<QVector<ModelSequence>>::success(std::move(sequences));
}

} // namespace Domain::Model
