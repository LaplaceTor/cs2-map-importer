# Material 与纹理处理 API 字典 (`Domain::Material`, `src/Domain/Material/`)

> 返回总索引：[`../INDEX.md`](../INDEX.md)。本页覆盖纯进程内材质解析、翻译、Proxy 编译、CPU 纹理合成、VTF/TGA/PNG 编解码、天空盒与 PBR 纹理管线。

---

## 1. 色彩空间与 UV 变换 (`Domain/Material/ColorSpace.h`)
* `UvTransform2D`（`VmtTransform` 别名）：Source 1 2D 纹理坐标变换（`center`, `scale`, `rotateDeg`, `translate`, `isIdentity()`）。
* `ColorSpace`：IEC 61966-2-1 转换——`srgbDecodeByte`（256 项 LUT）、`srgbToLinear`、`linearToSrgb`、`srgbEncodeFloat`、`quantizeLinear`。

## 2. VMT / legacy VMAT 解析 (`VmtDocument.h`, `VmtParser.h`)
* `VmtMaterial`：保留全部顶层及合并 DX9+ 参数（小写键含自定义 `$var`）与声明序 `proxies`，提供 `hasParam`/`stringParam`/`boolParam`/`intParam`/`floatParam`/`colorParam`/`vec2Param`/`vec3Param`/`transformParam`/`normalizedTexturePath`。
* `VmtParser` (`Domain/Material/VmtParser.h`)：
  * `parse(utf8Content, relativeVmtPath, includeResolver)` / `parseString`：使用 `Core::KeyValues` VMT 方言，递归展平 `Patch`（`include`/`insert`/`replace`），合并 DX9+ 条件块并跳过 DX6/7/8 块。
  * `inspectLegacyVmat(utf8Content) → VmatLegacyInspectResult`：轻量预过滤，快速拒绝 KV3 或无 `legacy_import` 的现代 `.vmat`。
  * `parseLegacyVmat(utf8Content, relativePath, includeResolver) → Result<VmatLegacyDocument>`：解析 `source1import` 旧 `.vmat` 的 Layer0 贴图槽与 `legacy_import` 块。
  * 静态辅助：`normalizeShaderName`、`normalizeVmtPath`、`normalizeTexturePath`、`parseColor`/`parseVec2`/`parseVec3`/`parseTransform`。

## 3. VMT → CS2 VMAT 翻译与 Proxy 编译
* `MaterialConvertTypes.h` (`Domain/Material/MaterialConvertTypes.h`)：`TargetShader`（15 种 CS2 `.vfx` + `ExplicitVtexOnly` + `Skip`）、`DetailHandlingMode`、`MaterialUsage`、`MaterialTranslatePolicy`、`VtfProbeInfo`、`TextureExportFlavor`、`TextureExportItem`、`MaterialPlan`、`VmatBuildOutput`、`targetShaderFileName`。
* `MaterialTranslator` (`Domain/Material/MaterialTranslator.h`)：
  * Stage 1：`plan(vmt, vtfProbes, policy, usage) → MaterialPlan`（着色器路由、贴图导出清单、显式 `.vtex` 预设）。
  * Stage 2：`buildVmat(vmt, plan, exportedPaths, policy, atlasInfo) → Result<VmatBuildOutput>`（经 `Core::KeyValues::KeyValuesWriter` 写出 `Layer0` `.vmat`）。
* `MaterialProxyCompiler` (`Domain/Material/MaterialProxyCompiler.h`)：
  * `analyzeRoutingHints(vmt) → ProxyRoutingHints`（`plan()` 前的路由前置提示）。
  * `compile(vmt, targetShader, atlasInfo) → MaterialAnimationPlan`（SSA 符号求值 + 常量折叠 + CSE，生成静态覆盖、GPU 原生滚动/图集参数或 `DynamicParams`）。

## 4. 纯内存 CPU 像素合成 (`MaterialTextureSynthesizer.h`)
* `MaterialTextureSynthesizer` (`Domain/Material/MaterialTextureSynthesizer.h`)：全部确定性无磁盘 I/O，支持 `CancellationToken`，输出 Straight `RGBA8888`/`RGB888`/`Grayscale8`：
  * 颜色/Alpha/裁剪/着色：`hasNonOpaqueAlpha`、`exportOpaqueColor`、`exportStraightRgba`、`extractAlphaMask`、`cropSubrect`、`bakeLinearTint`、`combineTwoTextures`。
  * 粗糙度与金属度重建：`synthesizeRoughnessFromSpecMask`、`remapSource1ImportRoughness`、`synthesizeRoughnessFromPhongExponentTexture`、`roughnessFromPhongExponent`、`surfacePropBaselineRoughness`、`isMetallicSurfaceProp`、`synthesizeMetalnessFromSpecMask`、`synthesizeMetalnessFromSource1ImportRoughness`。
  * 法线与通道遮罩：`convertSsbumpToNormal`、`flipNormalGreenChannel`、`extractChannelMask`、`extractLuminanceMask`。
  * 动画图集：`synthesizeUniformGridAtlas(frames, extractAlphaAtlas, token, maxAtlasDim = 4096) → Result<TextureAtlasResult>`（2 的幂均匀网格图集）。

## 5. 显式 `.vtex` / `.mks` 与编解码器
* `VtexBuilder` (`Domain/Material/VtexBuilder.h`)：`buildVtex(VtexBuildRequest)`（`VtexPreset`: `Sprite2DAlpha`/`Sprite2DOpaque`/`DualInputColorTrans`/`NormalMap2D`/`Cubemap2D`/`Volume3DLut`）、`buildMultiFrameMks`、`buildSheetMks`。
* `VtfCodec` (`Domain/Material/VtfCodec.h`)：原生 PC VTF v7.0–7.6（BC1–BC5、HDR、`AXC` Deflate）解码——`read`、`readHeader`/`readHeaderFromMemory`、`readSlice`（frame/face/depthSlice）、`readFloatSlice`（保留 HDR > 1.0 动态范围）、`readSheetFromMemory`（解析 `VTF_RSRC_SHEET` 粒子图集）。
* `TgaCodec` (`Domain/Material/TgaCodec.h`)：`read(path)`、`encodeRgba32(QImage)`、`isTgaExtension`。
* `TextureImage` & `TextureIO` (`TextureImage.h`, `TextureIO.h`)：平面浮点工作缓冲（`sampleBilinearWrapped`/`Clamped`）与宽读（PNG/JPG/BMP/TGA/VTF）窄写（仅 PNG）IO：`loadTexture`/`writeTexture`、`readImage`/`writeImage`、`fromQImage`/`toQImage`（零磁盘转换）。
* `VtfConverter` (`VtfConverter.h`)：VTF 导出为 PNG/JPG/BMP/TGA/HDR。
* `SkyboxCubeBuilder` & `SkyboxTypes` (`SkyboxCubeBuilder.h`, `SkyboxTypes.h`)：Source 1 → Source 2 3D 天空盒 4x3 立体十字构建（12 物理接缝仲裁、`loadFacesFromDirectory`、`composeCubeImage`、`generateVmat`）。
* `TextureProcess/*` (`Domain/Material/TextureProcess/`)：PBR 纹理 CPU 生成管线（`HeightGenerator`、`NormalGenerator`、`AoGenerator`、`MetallicGenerator`、`SmoothnessGenerator`、`DiffuseEditor`、`ChannelPacker`、`TextureBlur`、`TexturePresets`）。
