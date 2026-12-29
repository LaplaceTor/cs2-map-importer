# Core 层 API 字典 (`cs2importer_core`, `src/Core/`)

> 返回总索引：[`../INDEX.md`](../INDEX.md)。通用无业务基础设施（零 Valve / UI / Application 依赖，仅链接 `PRIVATE Qt6::Core`）。

---

## 1. `Core::Async`
* `CancellationToken` (`Core/Async/CancellationToken.h`)：基于原子共享标志的协作式取消令牌，按值拷贝传递；提供 `cancel()`、`isCancelled()`。

## 2. `Core::Binary`
* `BinaryReader.h` (`Core/Binary/BinaryReader.h`)：
  * 字节视图：`asByteSpan(const QByteArray&)`、`toQByteArray(std::span<const std::byte>)`。
  * 固定偏移读取：`readU8`、`readU16LE/BE`、`readU32LE/BE`、`readI32LE`、`readU64LE`、`readF32LE`、`readPod<T>(span/QByteArrayView, offset, out)`、`readCString`、`readFixedString`、`readExactFromDevice(QIODevice&, dst, size)`、`decodeFloat16(uint16_t)`。
  * `BinarySpanReader`：带越界保护与错误锁存的游标读取器，提供 `position()`/`setPosition()`/`seek()`/`remaining()`/`hasRemaining()`/`isBigEndian()`/`setBigEndian()`、`hasError()`/`errorMessage()`/`clearError()` 及 `readInt8/UInt8/Int16/UInt16/Int32/UInt32/Int64/UInt64/Float/Double/Bytes/Pod/StringFixed/StringNullTerminated`。

## 3. `Core::Error` & `Core::Result<T>`
* `ErrorCode` (`Core/Error/ErrorCode.h`)：通用基础设施错误码（`Success`, `FileNotFound`, `InvalidPath`, `InvalidFile`, `CorruptedData`, `ArchiveOpenFailed`, `EntryNotFound`, `ProcessFailed`, `ProcessTimeout`, `ProcessCrashed`, `Cancelled`, `InvalidArgument`, `InvalidState`, `OperationFailed`, `Unknown` 等）。
* `Error` / `Exception` (`Core/Error/Error.h`, `Core/Error/Exception.h`)：结构化错误值对象（`code()`、`message()`、`details()`、`error.is(domainName, code)`）与跨线程异常载体。
* `ExecutionGuard` & `ExecutionContext` (`Core/Error/ExecutionGuard.h`)：单点异常转译与诊断富化屏障（`stage`, `resourcePath`, `targetPath`），零领域关键词猜词；仅用于任务顶层、对外同步入口及抛异常的底层/第三方调用点。
* `Result<T>` / `Result<void>` (`Core/Result/Result.h`)：`[[nodiscard]]` 四态单层结果载体（`Success` / `Failure` / `Cancelled` / `Skipped`，支持 `partialValue`）；提供 `isSuccess/isFailure/isCancelled/isSkipped()`、`value()`/`valueOr()`、`error()`/`message()`/`details()` 及：
  * `template <typename U> Result<U> propagateNonSuccess() const`
  * `template <typename Fn> auto map(Fn&& fn) const`

## 4. `Core::Path` & `Core::FileSystem`
* `FilesystemPath` (`Core/Path/FilesystemPath.h`)：
  * **Tier 1 逻辑边界**：`isSubpathOf(baseDir)`、`contains(childPath)`、`resolveBelow(subpath)`（`weakly_canonical`，拦截 `../`、绝对路径、盘符冒号与 NTFS ADS）。
  * **Tier 2 物理内核句柄边界**：`verifyHandleWithinBase`、`verifyFileWithinBase(const QFileDevice&, baseDir)`（Win32 `GetFinalPathNameByHandleW`，防 TOCTOU 与 Junction 逃逸）。
* `PathUtils` (`Core/Path/PathUtils.h`)：`normalize`、`filename`、`extension`、`directory`、`relativePath`、`isSubpath`、`normalizeSearchRoot`（保留 `C:/` 去尾部 `/`）、`sanitizeFilename`、`sanitizeIdentifier`。
* `FileSystem` (`Core/FileSystem/FileSystem.h`)：`exists`、`isFile`、`isDirectory`、`createDirectory`、`remove`、`readAll`、`writeAll(path, data, expectedBaseDir)`、`copy`/`move`（支持 `CancellationToken` + `expectedBaseDir` Tier 1/2 校验）以及：
  * `collectFilesByExtension(inputPaths, allowedExtensions, token = {}, outCancelled = nullptr, nativeSeparators = false, includeMissingMatchingFiles = false)`：递归展开文件与目录，不区分大小写匹配扩展名并去重排序。
* `AtomicFile` (`Core/FileSystem/AtomicFile.h`)：临时文件原子重命名落盘，内置 `expectedBaseDir` Tier 1/2 校验；提供 `open()`、`device()`、`write()`、`commit()`。
* `DirectorySnapshot` (`Core/FileSystem/DirectorySnapshot.h`) / `FileLease` (`Core/FileSystem/FileLease.h`)：目录递归快照 / RAII 排他文件租约。

## 5. `Core::KeyValues` (KV1 & KV3)
* **KV1 / VDF / VMF / VMT**：
  * `KeyValuesLexer` (`Core/KeyValues/KeyValuesLexer.h`)：UTF-8 64KB 滑窗流式词法器（`QIODevice*` / `QByteArray` / `QString`，跳过 BOM），预设 `vdfDefault()` / `vmf()` / `vmt()`（VMT 不反转义且在 `{`/`}` 截断无引号 token）。
  * `KeyValuesReader` (`Core/KeyValues/KeyValuesReader.h`)：Pull 解析器（`readNext()`、`readSubtree()`、`skipCurrentSection()`、`readDocument()`），预设 `vdfDefault()` / `vmf()` / `vmt()`。
  * `KeyValuesWriter` (`Core/KeyValues/KeyValuesWriter.h`)：双模 Push UTF-8 序列化器（内存 / `QIODevice*` 64KB 刷写），含 `startSection/endSection/writeProperty`、零转码 `*Utf8` 快路径、`writeNode`、`toUtf8`/`toString`/`write`，预设 `vdfDefault()` / `vmf(nullOutput)`。
  * `KeyValuesNode` / `KeyValuesDocument` (`KeyValuesNode.h`, `KeyValuesDocument.h`)：DOM 模型，支持方言透传与 `AtomicFile`（含 `expectedBaseDir`）原子落盘。
* **KV3 DOM 与写盘**：
  * `Kv3Document.h` (`Core/KeyValues/Kv3Document.h`)：`Kv3ResourceString`（输出 `resource:"..."`）、`Kv3Value`、`Kv3Array`（含 `fromVec3` / `fromColor3` / `fromColor4`）、`Kv3Object`（保序 `set` / `append` / `contains` / `find` / `remove`）。
  * `Kv3Writer` (`Core/KeyValues/Kv3Writer.h`)：`kGenericHeader`、`Kv3FloatFormat`（`CompactGeneral` / `FixedTrimmed` / `FixedDotZero`）、`escapeString`、`formatKey`、`formatFixedFloat`、`writeToString`、`writeTextToFile`、`writeToFile`（原子写盘 + Tier 2 边界校验）。

## 6. `Core::Hash`, `Core::Temp`, `Core::Process`, `Core::Logging`
* `Sha256` (`Core/Hash/Sha256.h`)：`compute(path, token)` / `compute(data)`，64KB 分块流式计算，输出 64 位小写 hex。
* `TempFile` / `TempDirectory` (`Core/Temp/TempFile.h`, `Core/Temp/TempDirectory.h`)：RAII 临时文件/目录；`TempFile::create` 将相对模板自动解析到系统临时目录，提供 `dismiss()`/`release()`/`cleanup()`。
* `ProcessRunner` / `ProcessOptions` / `ProcessResult` (`Core/Process/ProcessRunner.h`)：逐行流式回调（`onStdOutLine`/`onStdErrLine`）、超时、`CancellationToken`、`toError()`/`toErrorCode()` 机械映射。
* **日志 (`Core::Logging`)**：
  * `LogManager` (`Core/Logging/LogManager.h`)：`createTask`、`createWorkflowTask`、`createChildTask`、`createToolTask`、`cancelTask`（BFS 级联取消）、`forceTaskState`、`flushTask(taskId)`、`taskSnapshots()`、`reportFault`/`beginFaultDraining`/`terminateAfterFault`。
  * `TaskLoggingContext` (`Core/Logging/TaskLoggingContext.h`)：8KB/50ms/Error 自动刷盘；`info`/`warning`/`error`/`debug`/`command`、`updateProgress`/`updateCurrentMessage`、`logExternalToolOutput`、`forceTerminalState`，及隐藏工具子任务封装 `createToolSubTask` / `finishToolSubTask` / `failToolSubTask` / `cancelToolSubTask`。
  * `TaskFileSink` / `LogFileManager` / `ApplicationLogger` / `TaskSnapshot` / `FaultBarrier`。UI 层严禁直接包含 `Core/Logging/*`，仅走 `Application::Logging::TaskLogService`。
