# Model 原生导入 API 字典 (`Domain::Model`, `src/Domain/Model/`)

> 返回总索引：[`../INDEX.md`](../INDEX.md)。本页覆盖纯进程内 Source 1 模型解析、CS2 官方 86 骨角色骨架加载与重定向、零 SDK Binary FBX 7.4 与 `modeldoc41` `.vmdl` 写出。

---

## 1. IR 与配置 (`ModelTypes.h`, `ModelConvertConfig.h`)
* `ModelConvertConfig` (`Domain/Model/ModelConvertConfig.h`)：`importPhysics`、`importAnimations`、`importAllLods`、`highPrecisionTangentsAndUvs`、`preserveAllBones`、`characterRigMode`（`CharacterRigMode`: `Off`, `ConstraintDrive`, `DirectRebind`）。
* `ModelAsset` (`Domain/Model/ModelTypes.h`)：顶层模型 IR，包含：
  * 几何与表情：`ModelBodyPart` / `ModelSubModel` / `ModelLod` / `ModelMesh` / `ModelVertex` / `ModelFlexChannel`；
  * 骨架与约束：`ModelBone`、`ModelJiggleBone`、`ModelBoneConstraint`、`ModelAnimGraph2Binding`、`ModelNmSkeletonBinding`；
  * 附着点、碰撞盒与动画：`ModelAttachment`、`ModelHitboxSet`、`ModelSequence` / `ModelAnimTrack` / `ModelAnimEvent`；
  * 物理：`ModelPhysicsData`（`ModelPhysicsSolid` / `ModelPhysicsHull` / `ModelRagdollConstraint`）。

## 2. Source 1 二进制模型解析 (`Source1ModelParser.h`)
* `RawModelInputs`：`mdlBytes`, `vvdBytes`, `vtxBytes`, `phyBytes`, `aniBytes`（均 `QByteArrayView`）+ `sourceDisplayPath`。
* `Source1ModelParser` (`Domain/Model/Source1ModelParser.h`)：
  * `probeCanonicalModelPath(mdlBytes)`：零分配快速提取规范小写 `"models/..."` 路径（兼容 `studiohdr2_t.szNameIndex`）。
  * `parse(inputs, config, token) → Result<ModelAsset>`：解析 `.mdl/.vvd/.dx90.vtx/.phy/.ani` 为完整 IR。
  * `parseExternalIncludeAnimations(includeMdlBytes, includeAniBytes, targetSkeleton, token) → Result<QVector<ModelSequence>>`：解析外部 `$includemodel` 动画并按骨骼名重定向至目标骨架。

## 3. CS2 官方角色骨架与重定向
* `Cs2CharacterSkeletonLoader` (`Domain/Model/Cs2CharacterSkeletonLoader.h`)：通过 `Domain::Tool::ResourceInfoTool`（`resourceinfo.exe -b DATA -baremode`）提取官方 CS2 86 骨角色骨架（不手写二进制 KV3 解析器）：
  * `loadFromCs2BaseDir(cs2BaseDir, token, taskCtx*) → Result<Cs2OfficialSkeleton>`
  * `parseKv3DataText(kv3Text, sourceLabel)`
  * 静态权威常量：`canonicalBoneNames()`、`officialConstraints()`、`officialAnimGraphs()`、`officialNmSkeletons()`。
* `CharacterRigRetargeter` (`Domain/Model/CharacterRigRetargeter.h`)：
  * `detectSourceRig(asset) → SourceRigKind`（`Unknown`, `CsgoOfficial`, `ValveBiped`）。
  * `retarget(asset, officialSkeleton, mode) → Result<CharacterRigRetargetReport>`：原地对齐世界空间与朝向、剥离双骨架驱动层、保留自定义骨骼与 JiggleBone、将自定义本地动画重定向至 CS2 骨架；非角色模型以警告优雅跳过，不破坏混合批量导入。

## 4. Binary FBX 7.4 与 `.vmdl` 写出
* `ModelFbxWriter` (`Domain/Model/ModelFbxWriter.h`)：零 FBX SDK 原生 Binary FBX 7.4 (7400) 写出器（内置 CS2 `resourcecompiler` 实测不变式、zlib 压缩与 `expectedBaseDir` Tier 2 保护）：
  * `buildRenderMeshFbx` / `writeRenderMeshFbx(outPath, FbxRenderMeshWriteRequest, expectedBaseDir)`
  * `buildPhysicsFbx` / `writePhysicsFbx(outPath, ModelPhysicsData, expectedBaseDir)`
  * `buildAnimationFbx` / `writeAnimationFbx(outPath, bones, sequence, expectedBaseDir)`
  * `physicsHullGeometryName(solidIndex, hullIndex)`（与 `ModelVmdlWriter` 的 `PhysicsHullFile.import_filter.exception_list` 对齐）。
* `ModelVmdlWriter` (`Domain/Model/ModelVmdlWriter.h`)：生成 CS2 `format:modeldoc41` KV3 `.vmdl`（复用 `Core::KeyValues::KeyValuesReader` 与 `AtomicFile`）：
  * `buildVmdlText(VmdlWriteRequest)` / `writeVmdl(outPath, VmdlWriteRequest, expectedBaseDir)`。

## 5. Domain::Model 内部共享数学 (`Domain/Model/Internal/ModelMath.h`)
* 统一 `Vec3d` / `Quatd` / `Transformd` / `Mat3` / `Mat4`、四元数/欧拉角/矩阵互转（统一万向锁处理）与骨架层次世界变换，Model 内各解析/重定向/写出模块共享，勿在各 `.cpp` 重复实现。
