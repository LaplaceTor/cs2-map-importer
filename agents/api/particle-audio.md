# Particle 与 Audio API 字典 (`Domain::Particle`, `Domain::Audio`)

> 返回总索引：[`../INDEX.md`](../INDEX.md)。本页覆盖纯进程内 Source 1 粒子（DMX/PCF → CS2 `vpcf66` bv=12，零 `source1import.exe`）与音景（Soundscape → `.vsndevts`）领域引擎。

---

## 1. `Domain::Particle` (`src/Domain/Particle/`)

### 1.1 DMX 与 PCF 解析
* `DmxDocument.h` & `DmxBinaryReader` (`Domain/Particle/DmxBinaryReader.h`)：原生 C++20 DMX 二进制 v1–v5 解码器——`parse(std::span<const std::byte>, virtualFileName) → Result<DmxDocument>`（内部复用 `Core::Binary::BinarySpanReader`）。
* `PcfDocument.h` & `PcfParser` (`Domain/Particle/PcfParser.h`)：Source 1 `.pcf` 解析器——`parse(span, virtualPath)`、`parseDocument(dmx, virtualPath) → Result<PcfDocument>`。

### 1.2 算子字典与原生 `vpcf66` 翻译
* `ParticleOperatorCatalog` (`Domain/Particle/ParticleOperatorCatalog.h`)：权威 CS2 `particles.dll` 算子字典：
  * 53 个遗留 Source 1 算子别名（`resolveCanonicalName`）；
  * 49 个 `CParticleFunctionPreEmission` 子类路由表（`isPreEmissionClass`）；
  * 113+ 算子映射描述符（`findOperator(name, ParticleSourceSlot)`）与公共基类属性映射（`findCommonFunctionField`）；
  * 枚举字符串映射：`endCapModeToString`、`setMethodToString`、`collisionModeToString`、`traceSetToString`、`orientationTypeToString`、`colorBlendModeToString`。
* `ParticleTranslator` (`Domain/Particle/ParticleTranslator.h`)：纯内存 Source 1 PCF → CS2 `vpcf66`（`m_nBehaviorVersion = 12`）翻译引擎，零磁盘 I/O：
  * `translate(ParticleTranslateInput) → Result<ParticleTranslateResult>`（内置 6 项 bv=12 语义补偿：单写初始化器位掩码死代码消除、Trails/Ropes `VisibilityInputs` 清洗、Sprite 动画模式规整、`$splinetype` 仅警告不禁用渲染器、丢弃 `m_flEmissionScale`、V1→V2 路径/父级算子升级）。
  * `normalizeModelVmdlPath(rawModelPath)`：规范化为单前缀 `models/<norm>.vmdl`。

### 1.3 `vpcf66` KV3 写出
* `VpcfDocument.h` & `VpcfKv3Writer` (`Domain/Particle/VpcfKv3Writer.h`)：基于 `Core::KeyValues::Kv3Object` 与 `Core::KeyValues::Kv3Writer` 实现：
  * `kVpcf66Header`
  * `writeToString(const Kv3Object& root)`
  * `writeToFile(root, destPath, expectedBaseDir)`（原子写盘 + Tier 2 内核句柄校验）。

---

## 2. `Domain::Audio` (`src/Domain/Audio/`)

Source 1 `soundscapes_*.txt` → CS2 KV3 `.vsndevts` 完整领域链路：
* `Range.h` / `SoundscapeDefinition.h` / `SoundEvent.h`：音景与声音事件 IR。
* `SoundscapeParser` (`Domain/Audio/SoundscapeParser.h`)：基于 `Core::KeyValues` 解析 `soundscapes_*.txt`。
* `SoundLevelMapper` & `DspPresetRegistry` (`SoundLevelMapper.h`, `DspPresetRegistry.h`)：声压级与 DSP 预设映射。
* `SoundscapeToSoundEventConverter` (`SoundscapeToSoundEventConverter.h`)：领域语义转换（已正确处理目录名含 `.` 的扩展名替换）。
* `SoundEventKv3Writer` (`SoundEventKv3Writer.h`)：复用 `Core::KeyValues::Kv3Writer`（含字符串转义与原子写盘）——`writeToString(events)`、`writeToFile(filePath, events, expectedBaseDir)`。
