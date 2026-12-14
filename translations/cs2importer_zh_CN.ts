<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN" sourcelanguage="en">
<context>
    <name>AoGenerator</name>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/AoGenerator.cpp" line="24"/>
        <source>AO generation requires a valid normal image (3 channels)</source>
        <translation>环境光遮蔽生成需要有效的法线图像（3 通道）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/AoGenerator.cpp" line="30"/>
        <source>iteration and sample counts must be positive</source>
        <translation>迭代数与采样数必须为正</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/AoGenerator.cpp" line="36"/>
        <source>height texture is not valid</source>
        <translation>高度纹理无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/AoGenerator.cpp" line="52"/>
        <location filename="../src/Domain/Material/TextureProcess/AoGenerator.cpp" line="163"/>
        <source>failed to allocate working buffers</source>
        <translation>工作缓冲区分配失败</translation>
    </message>
</context>
<context>
    <name>Application::Material::MaterialConvertService</name>
    <message>
        <source>Source VMT path does not exist: %1</source>
        <translation type="vanished">源 VMT 路径不存在：%1</translation>
    </message>
    <message>
        <source>Ignoring non-VMT source file: %1</source>
        <translation type="vanished">已忽略非 VMT 源文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="288"/>
        <source>Using local virtual Source 1 root: %1</source>
        <translation>使用本地虚拟 Source 1 根目录：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="365"/>
        <source>VMT &apos;%1&apos; is outside a &apos;materials/&apos; folder; mapping as &apos;%2&apos; and treating its directory as a virtual materials root</source>
        <translation>VMT“%1”位于 materials/ 目录结构之外，已映射为“%2”并将其所在目录视作虚拟 materials 根目录</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="512"/>
        <source>Prerequisite service is unavailable</source>
        <translation type="unfinished">前置准备服务不可用</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="534"/>
        <source>Invalid target addon name: %1</source>
        <translation type="unfinished">目标插件（Addon）名称无效：%1</translation>
    </message>
    <message>
        <source>No valid source VMT files specified</source>
        <translation type="vanished">未指定有效的源 VMT 文件</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="222"/>
        <source>Source material path does not exist: %1</source>
        <translation>源材质路径不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="242"/>
        <source>Ignoring unsupported source file: %1</source>
        <translation>已忽略不支持的源文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="445"/>
        <source>VMAT &apos;%1&apos; is outside a &apos;materials/&apos; folder; mapping as &apos;%2&apos; and treating its directory as a virtual materials root</source>
        <translation>VMAT“%1”位于 materials/ 目录结构之外，已映射为“%2”并将其所在目录视作虚拟 materials 根目录</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="453"/>
        <source>Skipping VMAT &apos;%1&apos;: superseded by source VMT at &apos;%2&apos;</source>
        <translation>跳过 VMAT“%1”：同相对路径“%2”存在原始 VMT，已优先使用 VMT</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="576"/>
        <source>No valid source VMT or legacy VMAT files specified</source>
        <translation>未指定有效的源 VMT 或含 legacy_import 的 VMAT 文件</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="579"/>
        <source>Starting material conversion for addon &apos;%1&apos; (%2 item(s))</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="587"/>
        <source>Material conversion workflow was cancelled</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="592"/>
        <source>Material conversion workflow was skipped: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="648"/>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="827"/>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1027"/>
        <source>MaterialConvertService instance must be managed by std::shared_ptr to start async operations</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="659"/>
        <source>Another material conversion operation is already in progress</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="709"/>
        <source>Convert Material: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="711"/>
        <source>Convert Materials (%1 items)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="766"/>
        <source>Failed to start async material conversion task: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="773"/>
        <source>Failed to start async material conversion task due to an unknown exception</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="837"/>
        <source>Another map material scan is already in progress</source>
        <translation>已有地图材质扫描任务正在进行中</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="872"/>
        <source>No map files were specified</source>
        <translation>未指定地图文件</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="906"/>
        <source>Map material scan was cancelled</source>
        <translation>地图材质扫描已取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="916"/>
        <source>Failed to scan map &apos;%1&apos;: %2</source>
        <translation>扫描地图“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="956"/>
        <source>Failed to scan selected map files</source>
        <translation>扫描所选地图文件失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1005"/>
        <source>Failed to start map material scan: %1</source>
        <translation>启动地图材质扫描失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1012"/>
        <source>Failed to start map material scan due to an unknown exception</source>
        <translation>启动地图材质扫描时发生未知异常</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1037"/>
        <source>Another material source scan is already in progress</source>
        <translation>已有材质文件扫描任务正在进行中</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1096"/>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1107"/>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1115"/>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1127"/>
        <source>Material source scan was cancelled</source>
        <translation>材质文件扫描已取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1177"/>
        <source>Failed to start material source scan: %1</source>
        <translation>启动材质文件扫描失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Material/MaterialConvertService.cpp" line="1184"/>
        <source>Failed to start material source scan due to an unknown exception</source>
        <translation>因未知异常，启动材质文件扫描失败</translation>
    </message>
</context>
<context>
    <name>Application::Model::ModelImportService</name>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="181"/>
        <source>Using local Source 1 model search root: %1</source>
        <translation>使用本地 Source 1 模型搜索根目录：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="207"/>
        <source>Source model path does not exist: %1</source>
        <translation>源模型路径不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="225"/>
        <source>Ignoring unsupported source file: %1</source>
        <translation>已忽略不支持的源文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="292"/>
        <source>Restored canonical path &apos;%1&apos; for loose MDL &apos;%2&apos;</source>
        <translation>已为独立 MDL“%2”还原规范路径“%1”</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="352"/>
        <source>Prerequisite service is unavailable</source>
        <translation>前置准备服务不可用</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="373"/>
        <source>Invalid target addon name: %1</source>
        <translation>目标插件（Addon）名称无效：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="409"/>
        <source>No valid source MDL model files specified</source>
        <translation>未指定有效的源 MDL 模型文件</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="412"/>
        <source>Starting model import for addon &apos;%1&apos; (%2 model(s))</source>
        <translation>开始为插件“%1”导入模型（共 %2 个）</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="420"/>
        <source>Model import workflow was cancelled</source>
        <translation>模型导入流程已取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="425"/>
        <source>Model import workflow was skipped: %1</source>
        <translation>模型导入流程已跳过：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="480"/>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="633"/>
        <source>ModelImportService instance must be managed by std::shared_ptr to start async operations</source>
        <translation>ModelImportService 实例必须由 std::shared_ptr 管理才能启动异步操作</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="491"/>
        <source>Another model import operation is already in progress</source>
        <translation>已有另一个模型导入任务正在进行中</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="528"/>
        <source>Import Model: %1</source>
        <translation>导入模型：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="530"/>
        <source>Import Models (%1 items)</source>
        <translation>导入模型（%1 项）</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="585"/>
        <source>Failed to start async model import task: %1</source>
        <translation>启动异步模型导入任务失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="592"/>
        <source>Failed to start async model import task due to an unknown exception</source>
        <translation>由于未知异常，启动异步模型导入任务失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="643"/>
        <source>Another map model scan is already in progress</source>
        <translation>已有另一个地图模型扫描任务正在进行中</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="678"/>
        <source>No map files were specified</source>
        <translation>未指定地图文件</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="711"/>
        <source>Map model scan was cancelled</source>
        <translation>地图模型扫描已取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="721"/>
        <source>Failed to scan map &apos;%1&apos;: %2</source>
        <translation>扫描地图“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="755"/>
        <source>Failed to scan selected map files</source>
        <translation>扫描所选地图文件失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="803"/>
        <source>Failed to start map model scan: %1</source>
        <translation>启动地图模型扫描失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Model/ModelImportService.cpp" line="810"/>
        <source>Failed to start map model scan due to an unknown exception</source>
        <translation>由于未知异常，启动地图模型扫描失败</translation>
    </message>
</context>
<context>
    <name>AssetExtractor</name>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="140"/>
        <source>Companion extraction failed for &apos;%1&apos;: %2</source>
        <translation>提取伴随文件失败：&apos;%1&apos;：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="146"/>
        <source>Companion &apos;%1&apos; not present in target &apos;%2&apos;</source>
        <translation>目标 &apos;%2&apos; 中不存在伴随文件 &apos;%1&apos;</translation>
    </message>
    <message>
        <source>relative asset path is empty</source>
        <translation type="vanished">资源相对路径为空</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="171"/>
        <source>destination content directory is empty or invalid</source>
        <translation>目标 content 目录为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="29"/>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="67"/>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="113"/>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="165"/>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="279"/>
        <source>Asset extraction cancelled</source>
        <translation>资源提取已取消</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="124"/>
        <source>Companion path &apos;%1&apos; traverses outside destination directory</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="177"/>
        <source>asset relative path is empty</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="184"/>
        <source>asset path traverses outside destination directory</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="217"/>
        <source>Extracted &apos;%1&apos; from loose folder &apos;%2&apos;</source>
        <translation>已从松散文件夹 &apos;%2&apos; 提取 &apos;%1&apos;</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="242"/>
        <source>Asset extraction failed while searching &apos;%1&apos;</source>
        <translation>在 &apos;%1&apos; 中搜索资源时提取失败</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="248"/>
        <source>Asset &apos;%1&apos; was not found in winning VPK</source>
        <translation>在命中 VPK 中未找到资源 &apos;%1&apos;</translation>
    </message>
    <message>
        <source>Asset &apos;%1&apos; not found in target &apos;%2&apos;</source>
        <translation type="vanished">目标 &apos;%2&apos; 中未找到资源 &apos;%1&apos;</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="253"/>
        <source>Extracted &apos;%1&apos; from &apos;%2&apos;</source>
        <translation>已从 &apos;%2&apos; 提取 &apos;%1&apos;</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetExtractor.cpp" line="302"/>
        <source>Asset &apos;%1&apos; was not found in any search target</source>
        <translation>在任何搜索目标中都未找到资源 &apos;%1&apos;</translation>
    </message>
</context>
<context>
    <name>AssetLocateStrategy</name>
    <message>
        <location filename="../src/Domain/Asset/AssetLocateStrategy.cpp" line="32"/>
        <location filename="../src/Domain/Asset/AssetLocateStrategy.cpp" line="70"/>
        <location filename="../src/Domain/Asset/AssetLocateStrategy.cpp" line="96"/>
        <location filename="../src/Domain/Asset/AssetLocateStrategy.cpp" line="130"/>
        <source>Asset location cancelled</source>
        <translation>资源定位已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Asset/AssetLocateStrategy.cpp" line="76"/>
        <location filename="../src/Domain/Asset/AssetLocateStrategy.cpp" line="83"/>
        <source>Relative asset path is empty</source>
        <translation>资源相对路径为空</translation>
    </message>
</context>
<context>
    <name>AssetLocator</name>
    <message>
        <source>relative asset path is empty</source>
        <translation type="vanished">资源相对路径为空</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetLocator.cpp" line="59"/>
        <source>Found pack entry &apos;%1&apos; in &apos;%2&apos;</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetLocator.cpp" line="65"/>
        <source>Asset &apos;%1&apos; exists natively in CS2, skipping extraction</source>
        <translation>资源 &apos;%1&apos; 在 CS2 原生已存在，跳过提取</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetLocator.cpp" line="103"/>
        <source>Asset &apos;%1&apos; exists natively in CS2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <source>Asset extraction cancelled</source>
        <translation type="vanished">资源提取已取消</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetLocator.cpp" line="52"/>
        <source>Found loose file &apos;%1&apos; in &apos;%2&apos;</source>
        <translation>在 &apos;%2&apos; 中找到松散文件 &apos;%1&apos;</translation>
    </message>
    <message>
        <source>Asset &apos;%1&apos; not in VPK index</source>
        <translation type="vanished">资源 &apos;%1&apos; 不在 VPK 索引中</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/AssetLocator.cpp" line="75"/>
        <source>Asset &apos;%1&apos; was not found in any search target</source>
        <translation>在任何搜索目标中都未找到资源 &apos;%1&apos;</translation>
    </message>
    <message>
        <source>Failed to probe archive &apos;%1&apos;</source>
        <translation type="vanished">探测归档 &apos;%1&apos; 失败</translation>
    </message>
    <message>
        <source>Asset &apos;%1&apos; was not found in winning VPK</source>
        <translation type="vanished">在命中 VPK 中未找到资源 &apos;%1&apos;</translation>
    </message>
    <message>
        <source>Asset &apos;%1&apos; not found in target &apos;%2&apos;</source>
        <translation type="vanished">目标 &apos;%2&apos; 中未找到资源 &apos;%1&apos;</translation>
    </message>
</context>
<context>
    <name>AsyncTaskRunner</name>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="273"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="421"/>
        <source>%1 (%2)</source>
        <translation>%1 (%2)</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="278"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="282"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="286"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="427"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="434"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="441"/>
        <source>Task &apos;%1&apos; failed</source>
        <translation>任务 &apos;%1&apos; 失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="375"/>
        <source>Failed to create task context for &apos;%1&apos; (invalid parentTaskId: %2)</source>
        <translation>无法为 &apos;%1&apos; 创建任务上下文（无效的 parentTaskId：%2）</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="446"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="599"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="605"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="611"/>
        <source>Task failed with uncaught exception</source>
        <translation>任务因未捕获的异常而失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="495"/>
        <source>Contract violation: worker returned Result::success after task failed</source>
        <translation>契约冲突：任务已失败，但工作函数返回了 Result::success</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="497"/>
        <source>Contract violation: Task completed with logged errors or explicit failure</source>
        <translation>契约冲突：任务存在已记录的错误或显式失败，却被标记为完成</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="499"/>
        <source>Contract violation: worker returned Result::cancelled after task failed with errors</source>
        <translation>契约冲突：任务已因错误失败，但工作函数返回了 Result::cancelled</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="500"/>
        <source>Contract violation: Task failed with errors before cancellation</source>
        <translation>契约冲突：任务在取消前已因错误失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="502"/>
        <source>Contract violation: worker returned Result::skipped after task failed with errors</source>
        <translation>契约冲突：任务已因错误失败，但工作函数返回了 Result::skipped</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="503"/>
        <source>Contract violation: Task failed with errors before skipping</source>
        <translation>契约冲突：任务在跳过前已因错误失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="507"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="520"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="543"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="572"/>
        <source>Task failed</source>
        <translation>任务失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="512"/>
        <source>Contract violation: worker returned Result::success after task was cancelled</source>
        <translation>契约冲突：任务已取消，但工作函数返回了 Result::success</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="513"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="523"/>
        <source>Contract violation: Task was cancelled</source>
        <translation>契约冲突：任务已被取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="515"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="525"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="529"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="548"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="564"/>
        <source>Cancelled</source>
        <translation>已取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="517"/>
        <source>Contract violation: worker returned Result::failure after task was cancelled</source>
        <translation>契约冲突：任务已取消，但工作函数返回了 Result::failure</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="522"/>
        <source>Contract violation: worker returned Result::skipped after task was cancelled</source>
        <translation>契约冲突：任务已取消，但工作函数返回了 Result::skipped</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="535"/>
        <source>Contract violation: worker returned Result::success after task was skipped</source>
        <translation>契约冲突：任务已跳过，但工作函数返回了 Result::success</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="536"/>
        <source>Contract violation: Task was skipped</source>
        <translation>契约冲突：任务已被跳过</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="538"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="552"/>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="568"/>
        <source>Skipped</source>
        <translation>已跳过</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="540"/>
        <source>Contract violation: worker returned Result::failure after task was skipped</source>
        <translation>契约冲突：任务已跳过，但工作函数返回了 Result::failure</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="545"/>
        <source>Contract violation: worker returned Result::cancelled after task was skipped</source>
        <translation>契约冲突：任务已跳过，但工作函数返回了 Result::cancelled</translation>
    </message>
    <message>
        <location filename="../src/Application/Async/AsyncTaskRunner.h" line="560"/>
        <source>Completed</source>
        <translation>已完成</translation>
    </message>
</context>
<context>
    <name>AtomicFile</name>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="54"/>
        <source>Cannot open AtomicFile: Already committed</source>
        <translation>无法打开 AtomicFile：已提交</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="63"/>
        <source>Cannot open AtomicFile: Target path is empty</source>
        <translation>无法打开 AtomicFile：目标路径为空</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="70"/>
        <source>Security boundary violation: Target file &apos;%1&apos; is not within expected base directory &apos;%2&apos;</source>
        <translation>安全边界违规：目标文件“%1”不在预期的基目录“%2”内</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="81"/>
        <source>Failed to create parent directory for atomic write: %1</source>
        <translation>为原子写入创建父目录失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="89"/>
        <source>Failed to open QSaveFile for target &apos;%1&apos;: %2</source>
        <translation>为 %1 打开 QSaveFile 失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="100"/>
        <source>Security boundary violation: Atomic write target &apos;%1&apos; escaped expected base directory &apos;%2&apos; via reparse point or symlink</source>
        <translation>安全边界违规：原子写入目标“%1”经由重解析点或符号链接逃逸出预期的基目录“%2”</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="127"/>
        <source>AtomicFile QSaveFile is not open</source>
        <translation>AtomicFile 的 QSaveFile 未打开</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="137"/>
        <source>Failed to write to QSaveFile for target &apos;%1&apos;: null data buffer</source>
        <translation>写入 %1 的 QSaveFile 失败：空数据缓冲区</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="147"/>
        <source>Failed to write to QSaveFile for target &apos;%1&apos;: %2</source>
        <translation>写入 %1 的 QSaveFile 失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="162"/>
        <source>Cannot commit AtomicFile: File was not opened or written</source>
        <translation>无法提交 AtomicFile：文件未打开或未写入</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="168"/>
        <source>Failed to commit QSaveFile for target &apos;%1&apos;: %2</source>
        <translation>提交 %1 的 QSaveFile 失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/AtomicFile.cpp" line="181"/>
        <source>Security boundary violation: Committed file &apos;%1&apos; escaped expected base directory &apos;%2&apos;</source>
        <translation>安全边界违规：提交的文件“%1”逃逸出预期的基目录“%2”</translation>
    </message>
</context>
<context>
    <name>BspDecompileWorkflow</name>
    <message>
        <location filename="../src/Workflow/Common/BspDecompileWorkflow.cpp" line="48"/>
        <source>Decompiling BSP &apos;%1&apos; to &apos;%2&apos;</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/BspDecompileWorkflow.cpp" line="62"/>
        <source>Decompiled protected BSP &apos;%1&apos; (v%2, %3, methods: %4) to &apos;%5&apos;</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/BspDecompileWorkflow.cpp" line="71"/>
        <source>Decompiled BSP &apos;%1&apos; (v%2, %3) to &apos;%4&apos;</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/BspDecompileWorkflow.cpp" line="79"/>
        <source>BSP decompilation cancelled</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/BspDecompileWorkflow.cpp" line="81"/>
        <source>Failed to decompile BSP &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>BspDecompiler</name>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="113"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="138"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="172"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="221"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="255"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="293"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="301"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="351"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="368"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="464"/>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="510"/>
        <source>BSP decompilation cancelled</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="227"/>
        <source>Input BSP path is empty or invalid</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="374"/>
        <source>Output VMF path is empty or invalid</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="424"/>
        <source>Failed to open temporary VMF body file: %1</source>
        <translation>打开临时 VMF 正文文件失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="431"/>
        <source>Security boundary violation: Temporary VMF body file escaped system temp directory</source>
        <translation>安全边界违规：临时 VMF 正文文件逃逸出系统临时目录</translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="475"/>
        <source>Failed to obtain output device for &apos;%1&apos;</source>
        <translation>获取“%1”的输出设备失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="500"/>
        <source>Failed to rewind temporary VMF body file: %1</source>
        <translation>重置临时 VMF 正文文件读取位置失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="519"/>
        <source>Failed to read temporary VMF body file: %1</source>
        <translation>读取临时 VMF 正文文件失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/BspDecompiler.cpp" line="534"/>
        <source>Failed to write VMF output &apos;%1&apos;: %2</source>
        <translation>写入 VMF 输出“%1”失败：%2</translation>
    </message>
</context>
<context>
    <name>BspEmbeddedExtractor</name>
    <message>
        <source>BSP file path is empty or invalid</source>
        <translation type="vanished">BSP 文件路径为空或无效</translation>
    </message>
    <message>
        <source>BSP file not found</source>
        <translation type="vanished">未找到 BSP 文件</translation>
    </message>
    <message>
        <source>destination directory is empty or invalid</source>
        <translation type="vanished">目标目录为空或无效</translation>
    </message>
    <message>
        <source>BSP embedded file extraction cancelled</source>
        <translation type="vanished">BSP 内嵌文件提取已取消</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/BspEmbeddedExtractor.cpp" line="20"/>
        <source>Extracted %1 embedded file(s) from &apos;%2&apos; to &apos;%3&apos;</source>
        <translation>已从 &apos;%2&apos; 提取 %1 个内嵌文件到 &apos;%3&apos;</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/BspEmbeddedExtractor.cpp" line="24"/>
        <source>BSP embedded file extraction cancelled after %1 file(s)</source>
        <translation>BSP 内嵌文件提取在 %1 个文件后被取消</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/BspEmbeddedExtractor.cpp" line="27"/>
        <source>Failed to extract embedded files from &apos;%1&apos;: %2</source>
        <translation>从 &apos;%1&apos; 提取内嵌文件失败：%2</translation>
    </message>
</context>
<context>
    <name>BspFile</name>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="92"/>
        <source>Failed to open file for reading</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="100"/>
        <source>File size exceeds safety limit</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="113"/>
        <source>Failed to read file contents</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1166"/>
        <source>BSP loading cancelled</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1171"/>
        <source>BSP file path is empty or invalid</source>
        <translation type="unfinished">BSP 文件路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1176"/>
        <source>BSP file not found</source>
        <translation type="unfinished">未找到 BSP 文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1189"/>
        <source>Invalid or missing BSP header</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1197"/>
        <source>Loaded file is a ZIP archive, not a BSP file</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1204"/>
        <source>BSP file is shorter than minimum header size</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1227"/>
        <source>The GoldSrc BSP format is not supported</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1249"/>
        <source>Unknown BSP file signature</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1283"/>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="1300"/>
        <source>Invalid or truncated BSP header</source>
        <translation>无效或已截断的 BSP 文件头</translation>
    </message>
</context>
<context>
    <name>BspPackExtractor</name>
    <message>
        <source>BSP file path is empty or invalid</source>
        <translation type="vanished">BSP 文件路径为空或无效</translation>
    </message>
    <message>
        <source>BSP file not found</source>
        <translation type="vanished">未找到 BSP 文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/BspPackExtractor.cpp" line="60"/>
        <source>destination directory is empty or invalid</source>
        <translation>目标目录为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/BspPackExtractor.cpp" line="55"/>
        <location filename="../src/Domain/Package/BspPackExtractor.cpp" line="83"/>
        <location filename="../src/Domain/Package/BspPackExtractor.cpp" line="204"/>
        <source>BSP embedded file extraction cancelled</source>
        <translation>BSP 内嵌文件提取已取消</translation>
    </message>
    <message>
        <source>BSP file failed to load or has an invalid signature</source>
        <translation type="vanished">BSP 文件加载失败或签名无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/BspPackExtractor.cpp" line="78"/>
        <source>BSP contains no embedded files</source>
        <translation>BSP 不包含任何内嵌文件</translation>
    </message>
</context>
<context>
    <name>BspPakZipReader</name>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="130"/>
        <source>Deflate stream exceeds maximum supported size</source>
        <translation>Deflate 流超出最大支持大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="157"/>
        <source>Failed to initialize deflate stream</source>
        <translation>初始化 Deflate 解压流失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="166"/>
        <source>Deflate decompression failed or truncated entry</source>
        <translation>Deflate 解压失败或条目已截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="183"/>
        <source>BSP PAKFILE lump is smaller than minimum ZIP EOCD size</source>
        <translation>BSP PAKFILE 数据块小于最小 ZIP EOCD 大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="238"/>
        <source>ZIP End of Central Directory not found in BSP PAKFILE</source>
        <translation>BSP PAKFILE 中未找到 ZIP 中央目录结束标记</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="248"/>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="349"/>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="371"/>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="400"/>
        <source>BSP pack open cancelled</source>
        <translation>打开 BSP 内嵌包已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="253"/>
        <source>BSP file path is empty or invalid</source>
        <translation>BSP 文件路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="258"/>
        <source>BSP file not found</source>
        <translation>未找到 BSP 文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="266"/>
        <source>Failed to open BSP file</source>
        <translation>打开 BSP 文件失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="274"/>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="292"/>
        <source>BSP file header is truncated</source>
        <translation>BSP 文件头已截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="282"/>
        <source>Invalid VBSP signature</source>
        <translation>无效的 VBSP 签名</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="301"/>
        <source>BSP lump directory is truncated</source>
        <translation>BSP 数据块目录已截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="335"/>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="384"/>
        <source>BSP contains no embedded files</source>
        <translation>BSP 不包含任何内嵌文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="343"/>
        <source>BSP PAKFILE lump exceeds file size</source>
        <translation>BSP PAKFILE 数据块超出文件大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="355"/>
        <source>Failed to seek to BSP PAKFILE lump</source>
        <translation>定位至 BSP PAKFILE 数据块失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="364"/>
        <source>Failed to read BSP PAKFILE lump</source>
        <translation>读取 BSP PAKFILE 数据块失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="405"/>
        <source>Corrupted ZIP Central Directory record in BSP PAKFILE</source>
        <translation>BSP PAKFILE 中的 ZIP 中央目录记录已损坏</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="422"/>
        <source>Truncated ZIP Central Directory entry in BSP PAKFILE</source>
        <translation>BSP PAKFILE 中的 ZIP 中央目录条目已截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="503"/>
        <source>Entry path is empty</source>
        <translation>条目路径为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="510"/>
        <source>Entry path traverses outside archive</source>
        <translation>条目路径越界逃逸出归档</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="518"/>
        <source>Entry not found in BSP pack</source>
        <translation>BSP 内嵌包中未找到该条目</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="529"/>
        <source>BSP pack entry index out of range</source>
        <translation>BSP 内嵌包条目索引超出范围</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="538"/>
        <source>ZIP local file header out of bounds</source>
        <translation>ZIP 本地文件头越界</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="546"/>
        <source>Invalid ZIP local file header signature</source>
        <translation>无效的 ZIP 本地文件头签名</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="557"/>
        <source>ZIP entry payload exceeds BSP PAKFILE bounds</source>
        <translation>ZIP 条目数据超出 BSP PAKFILE 范围</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="564"/>
        <source>ZIP entry uncompressed size exceeds safety limit</source>
        <translation>ZIP 条目解压后大小超出安全限制</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="577"/>
        <source>Stored ZIP entry size mismatch</source>
        <translation>未压缩 ZIP 条目大小不匹配</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="589"/>
        <source>Truncated ZIP LZMA entry header</source>
        <translation>ZIP LZMA 条目头已截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="596"/>
        <source>Unsupported ZIP LZMA property size</source>
        <translation>不支持的 ZIP LZMA 属性大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/BspPakZipReader.cpp" line="609"/>
        <source>Unsupported ZIP compression method: %1</source>
        <translation>不支持的 ZIP 压缩方式：%1</translation>
    </message>
</context>
<context>
    <name>ChannelPacker</name>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/ChannelPacker.cpp" line="70"/>
        <source>at least one channel must be assigned</source>
        <translation>至少需要分配一个通道</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/ChannelPacker.cpp" line="83"/>
        <source>a packed source image is not valid</source>
        <translation>打包的源图像无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/ChannelPacker.cpp" line="92"/>
        <source>packed source images must share the same dimensions</source>
        <translation>打包的源图像必须尺寸一致</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/ChannelPacker.cpp" line="107"/>
        <source>a source image lacks the requested channel</source>
        <translation>源图像缺少所请求的通道</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/ChannelPacker.cpp" line="117"/>
        <source>failed to allocate packed output</source>
        <translation>打包输出分配失败</translation>
    </message>
</context>
<context>
    <name>CharacterRigRetargeter</name>
    <message>
        <location filename="../src/Domain/Model/CharacterRigRetargeter.cpp" line="1096"/>
        <source>Official CS2 86-bone skeleton is not loaded or invalid.</source>
        <translation>CS2 官方 86 骨骨架未加载或无效。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/CharacterRigRetargeter.cpp" line="1101"/>
        <source>Skipping character rig retargeting: model &apos;%1&apos; does not match CS:GO or ValveBiped character skeleton.</source>
        <translation>跳过人物骨架重定向：模型“%1”不匹配 CS:GO 或 ValveBiped 人物骨架。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/CharacterRigRetargeter.cpp" line="1362"/>
        <location filename="../src/Domain/Model/CharacterRigRetargeter.cpp" line="1569"/>
        <source>Model contains local sequence(s) matching official CS:GO actions (%1). They were retargeted and exported into CS2 AnimationList, but stock CS2 cannot override individual worldmodel.vnmgraph clips per model.</source>
        <translation>模型包含与 CS:GO 官方动作同名的本地序列（%1）。已重定向并导出至 CS2 AnimationList，但原版 CS2 无法按单模型覆盖 worldmodel.vnmgraph 中的官方动作。</translation>
    </message>
</context>
<context>
    <name>Cs2CharacterSkeletonLoader</name>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="194"/>
        <source>resourceinfo KV3 output does not start with an object.</source>
        <translation>resourceinfo 的 KV3 输出未以对象开头。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="206"/>
        <source>Malformed root property in resourceinfo KV3 output.</source>
        <translation>resourceinfo 的 KV3 输出中根属性格式错误。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="213"/>
        <source>Failed to parse m_modelSkeleton from resourceinfo KV3 output.</source>
        <translation>无法从 resourceinfo 的 KV3 输出解析 m_modelSkeleton。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="219"/>
        <source>Failed to parse m_animGraph2Refs from resourceinfo KV3 output.</source>
        <translation>无法从 resourceinfo 的 KV3 输出解析 m_animGraph2Refs。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="225"/>
        <source>Failed to parse m_vecNmSkeletonRefs from resourceinfo KV3 output.</source>
        <translation>无法从 resourceinfo 的 KV3 输出解析 m_vecNmSkeletonRefs。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="231"/>
        <source>Failed to skip property &apos;%1&apos; in resourceinfo KV3 output.</source>
        <translation>无法跳过 resourceinfo KV3 输出中的属性“%1”。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="242"/>
        <source>No m_modelSkeleton found in resourceinfo KV3 output.</source>
        <translation>resourceinfo 的 KV3 输出中未找到 m_modelSkeleton。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="833"/>
        <source>resourceinfo KV3 DATA output is empty.</source>
        <translation>resourceinfo 的 KV3 DATA 输出为空。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="850"/>
        <source>Inconsistent bone array lengths in CS2 m_modelSkeleton.</source>
        <translation>CS2 m_modelSkeleton 中的骨骼数组长度不一致。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="882"/>
        <source>CS2 agent skeleton is missing canonical bone &apos;%1&apos;.</source>
        <translation>CS2 探员骨架缺少标准骨骼“%1”。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="947"/>
        <source>CS2 installation directory path is empty.</source>
        <translation>CS2 安装目录路径为空。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="954"/>
        <source>CS2 resourceinfo.exe was not found in the CS2 installation directory.</source>
        <translation>在 CS2 安装目录中未找到 resourceinfo.exe。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="962"/>
        <source>CS2 game/csgo directory was not found.</source>
        <translation>未找到 CS2 的 game/csgo 目录。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="1011"/>
        <source>resourceinfo cancelled</source>
        <translation>resourceinfo 已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Cs2CharacterSkeletonLoader.cpp" line="1046"/>
        <source>Could not load an official CS2 character agent skeleton via resourceinfo.exe.</source>
        <translation>无法通过 resourceinfo.exe 加载 CS2 官方人物探员骨架。</translation>
    </message>
</context>
<context>
    <name>DiffuseEditor</name>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/DiffuseEditor.cpp" line="47"/>
        <source>diffuse editing requires a valid color image (3-4 channels)</source>
        <translation>漫反射编辑需要有效的颜色图像（3-4 通道）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/DiffuseEditor.cpp" line="53"/>
        <source>blur sizes must be positive</source>
        <translation>模糊尺寸必须为正</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/DiffuseEditor.cpp" line="90"/>
        <source>failed to allocate working buffers</source>
        <translation>工作缓冲区分配失败</translation>
    </message>
</context>
<context>
    <name>DirectorySnapshot</name>
    <message>
        <location filename="../src/Core/FileSystem/DirectorySnapshot.cpp" line="23"/>
        <source>Cannot capture directory snapshot: Path is empty</source>
        <translation>无法捕获目录快照：路径为空</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/DirectorySnapshot.cpp" line="30"/>
        <source>Directory does not exist: %1</source>
        <translation>目录不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/DirectorySnapshot.cpp" line="56"/>
        <source>Cannot compare DirectorySnapshots from different root directories: &apos;%1&apos; vs &apos;%2&apos;</source>
        <translation>无法比较来自不同根目录的目录快照：&apos;%1&apos; 与 &apos;%2&apos;</translation>
    </message>
</context>
<context>
    <name>DmxBinaryReader</name>
    <message>
        <location filename="../src/Domain/Particle/DmxBinaryReader.cpp" line="160"/>
        <source>Corrupted or truncated DMX binary data</source>
        <translation>DMX 二进制数据已损坏或被截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/DmxBinaryReader.cpp" line="659"/>
        <source>DMX input buffer is empty</source>
        <translation>DMX 输入缓冲区为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/DmxBinaryReader.cpp" line="670"/>
        <source>Invalid DMX header: missing null terminator</source>
        <translation>无效的 DMX 文件头：缺少空终止符</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/DmxBinaryReader.cpp" line="683"/>
        <source>Invalid DMX file header</source>
        <translation>无效的 DMX 文件头</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/DmxBinaryReader.cpp" line="691"/>
        <source>Unsupported DMX encoding &apos;%1&apos;; only binary DMX is supported</source>
        <translation>不支持的 DMX 编码“%1”；仅支持二进制 DMX</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/DmxBinaryReader.cpp" line="705"/>
        <source>Invalid numeric version in DMX header</source>
        <translation>DMX 文件头中的版本号无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/DmxBinaryReader.cpp" line="712"/>
        <source>Unsupported DMX binary version %1 (supported: 1-5)</source>
        <translation>不支持的 DMX 二进制版本 %1（支持版本：1-5）</translation>
    </message>
</context>
<context>
    <name>Domain::Bsp::Internal::AreaportalMapper</name>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspMappers.cpp" line="632"/>
        <source>Could not reallocate brush for portalKey %1.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspMappers.cpp" line="657"/>
        <source>Invalid areaportals, map was probably compiled with errors! Errors should be expected</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>Domain::Bsp::Internal::BspProtection</name>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspProtection.cpp" line="77"/>
        <source>VMEX entity flag (no_decomp)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspProtection.cpp" line="82"/>
        <source>VMEX texture flag (tools/locked)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspProtection.cpp" line="87"/>
        <source>VMEX protector brush flag</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspProtection.cpp" line="92"/>
        <source>BSPProtect entity encryption</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspProtection.cpp" line="97"/>
        <source>IID entity obfuscation</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspProtection.cpp" line="102"/>
        <source>IID nodraw texture hack</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspProtection.cpp" line="261"/>
        <source>Couldn&apos;t read pakfile: %1</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>Domain::Bsp::Internal::OccluderMapper</name>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspMappers.cpp" line="822"/>
        <source>Couldn&apos;t reallocate side %1 of occluder %2.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspMappers.cpp" line="871"/>
        <source>Couldn&apos;t reallocate side %1 of occluder %2, because reallocated brush belongs to different occluder %3</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>Domain::Bsp::Internal::TextureBuilder</name>
    <message>
        <location filename="../src/Domain/Bsp/Internal/TextureSource.cpp" line="394"/>
        <source>Invalid texinfo index: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/TextureSource.cpp" line="408"/>
        <source>Invalid texdata index: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/TextureSource.cpp" line="422"/>
        <source>Invalid texname index: %1</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>Domain::Bsp::Internal::TextureSource</name>
    <message>
        <location filename="../src/Domain/Bsp/Internal/TextureSource.cpp" line="598"/>
        <source>Error parsing cubemap position from regex, input: %1</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>DspPreset</name>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="10"/>
        <source>Normal (off)</source>
        <translation>无（关闭）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="11"/>
        <source>Generic</source>
        <translation>通用</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="12"/>
        <source>Metal Small</source>
        <translation>金属 小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="13"/>
        <source>Metal Medium</source>
        <translation>金属 中</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="14"/>
        <source>Metal Large</source>
        <translation>金属 大</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="15"/>
        <source>Tunnel Small</source>
        <translation>隧道 小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="16"/>
        <source>Tunnel Medium</source>
        <translation>隧道 中</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="17"/>
        <source>Tunnel Large</source>
        <translation>隧道 大</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="18"/>
        <source>Chamber Small</source>
        <translation>密室 小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="19"/>
        <source>Chamber Medium</source>
        <translation>密室 中</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="20"/>
        <source>Chamber Large</source>
        <translation>密室 大</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="21"/>
        <source>Bright Small</source>
        <translation>明亮 小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="22"/>
        <source>Bright Medium</source>
        <translation>明亮 中</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="23"/>
        <source>Bright Large</source>
        <translation>明亮 大</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="24"/>
        <source>Water 1</source>
        <translation>水声 1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="25"/>
        <source>Water 2</source>
        <translation>水声 2</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="26"/>
        <source>Water 3</source>
        <translation>水声 3</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="27"/>
        <source>Concrete Small</source>
        <translation>混凝土 小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="28"/>
        <source>Concrete Medium</source>
        <translation>混凝土 中</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="29"/>
        <source>Concrete Large</source>
        <translation>混凝土 大</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="30"/>
        <source>Outside Alley</source>
        <translation>室外 小巷</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="31"/>
        <source>Outside Street</source>
        <translation>室外 街道</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="32"/>
        <source>Outside Open</source>
        <translation>室外 开阔</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="33"/>
        <source>Cavern Small</source>
        <translation>洞穴 小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="34"/>
        <source>Cavern Medium</source>
        <translation>洞穴 中</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="35"/>
        <source>Cavern Large</source>
        <translation>洞穴 大</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="36"/>
        <source>Weirdo 1</source>
        <translation>怪异 1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="37"/>
        <source>Weirdo 2</source>
        <translation>怪异 2</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/DspPresetRegistry.cpp" line="38"/>
        <source>Weirdo 3</source>
        <translation>怪异 3</translation>
    </message>
</context>
<context>
    <name>ExecutionGuard</name>
    <message>
        <source>Unhandled standard exception</source>
        <translation type="vanished">未处理的标准异常</translation>
    </message>
    <message>
        <location filename="../src/Core/Error/ExecutionGuard.h" line="101"/>
        <source>Unhandled unknown exception</source>
        <translation>未处理的未知异常</translation>
    </message>
</context>
<context>
    <name>FileLease</name>
    <message>
        <location filename="../src/Core/FileSystem/FileLease.cpp" line="46"/>
        <source>File path is empty.</source>
        <translation>文件路径为空。</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileLease.cpp" line="51"/>
        <source>File does not exist: %1</source>
        <translation>文件不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileLease.cpp" line="55"/>
        <source>Path is not a regular file: %1</source>
        <translation>路径不是常规文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileLease.cpp" line="98"/>
        <source>Failed to acquire exclusive handle on &apos;%1&apos; (Windows Error %2): %3</source>
        <translation>获取 &apos;%1&apos; 的独占句柄失败（Windows 错误 %2）：%3</translation>
    </message>
</context>
<context>
    <name>FileSystem</name>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="45"/>
        <source>Cannot create directory: Path is empty</source>
        <translation>无法创建目录：路径为空</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="56"/>
        <source>Failed to create directory: %1</source>
        <translation>创建目录失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="64"/>
        <source>Cannot remove: Path is empty</source>
        <translation>无法删除：路径为空</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="77"/>
        <source>Failed to remove directory recursively: %1</source>
        <translation>递归删除目录失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="84"/>
        <source>Failed to remove file: %1 (%2)</source>
        <translation>删除文件失败：%1（%2）</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="98"/>
        <source>Copy cancelled</source>
        <translation>复制已取消</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="104"/>
        <source>Cannot copy: Source or destination path is empty</source>
        <translation>无法复制：源路径或目标路径为空</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="111"/>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="282"/>
        <source>Security boundary violation: Destination &apos;%1&apos; is not within expected base directory &apos;%2&apos;</source>
        <translation>安全边界违规：目标“%1”不在预期的基目录“%2”之内</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="120"/>
        <source>Cannot copy: Source path does not exist: %1</source>
        <translation>无法复制：源路径不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="132"/>
        <source>Cannot copy directory: Destination is inside source directory (%1 -&gt; %2)</source>
        <translation>无法复制目录：目标位于源目录内部（%1 -&gt; %2）</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="137"/>
        <source>Cannot copy directory: Source is inside destination directory (%1 -&gt; %2)</source>
        <translation>无法复制目录：源位于目标目录内部（%1 -&gt; %2）</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="149"/>
        <source>Cannot copy: Destination file already exists: %1</source>
        <translation>无法复制：目标文件已存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="155"/>
        <source>Cannot copy: Failed to overwrite existing destination file: %1</source>
        <translation>无法复制：覆盖已有目标文件失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="169"/>
        <source>Failed to open source file for reading: %1 (%2)</source>
        <translation>无法打开源文件进行读取：%1（%2）</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="176"/>
        <source>Failed to open destination file for writing: %1 (%2)</source>
        <translation>无法打开目标文件进行写入：%1（%2）</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="185"/>
        <source>Security boundary violation: Destination file &apos;%1&apos; escaped expected base directory &apos;%2&apos; via reparse point or symlink</source>
        <translation>安全边界违规：目标文件“%1”通过重解析点或符号链接逃逸出预期的基目录“%2”</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="199"/>
        <source>File copy cancelled</source>
        <translation>文件复制已取消</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="208"/>
        <source>Failed reading from %1: %2</source>
        <translation>从 %1 读取失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="218"/>
        <source>Failed writing to %1: %2</source>
        <translation>写入到 %1 失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="233"/>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="244"/>
        <source>Directory copy cancelled</source>
        <translation>目录复制已取消</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="269"/>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="390"/>
        <source>Move cancelled</source>
        <translation>移动已取消</translation>
    </message>
    <message>
        <source>Failed to copy file from %1 to %2</source>
        <translation type="vanished">从 %1 复制文件到 %2 失败</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="275"/>
        <source>Cannot move: Source or destination path is empty</source>
        <translation>无法移动：源路径或目标路径为空</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="291"/>
        <source>Cannot move: Source path does not exist: %1</source>
        <translation>无法移动：源路径不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="303"/>
        <source>Cannot move directory: Destination is inside source directory (%1 -&gt; %2)</source>
        <translation>无法移动目录：目标位于源目录内部（%1 -&gt; %2）</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="308"/>
        <source>Cannot move directory: Source is inside destination directory (%1 -&gt; %2)</source>
        <translation>无法移动目录：源位于目标目录内部（%1 -&gt; %2）</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="318"/>
        <source>Cannot move: Destination path already exists: %1</source>
        <translation>无法移动：目标路径已存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="330"/>
        <source>Cannot move: Failed to create temporary backup for existing destination: %1</source>
        <translation>无法移动：为已有目标创建临时备份失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="355"/>
        <source>Security boundary violation: Destination &apos;%1&apos; escaped expected base directory &apos;%2&apos;</source>
        <translation>安全边界违规：目标“%1”逃逸出预期的基目录“%2”</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="402"/>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="411"/>
        <source>Move partially completed: destination copy kept, source removal failed</source>
        <translation>移动部分完成：已保留目标副本，但删除源失败</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="428"/>
        <source>Cannot read file: Path is empty</source>
        <translation>无法读取文件：路径为空</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="435"/>
        <source>Cannot read file: File does not exist: %1</source>
        <translation>无法读取文件：文件不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="442"/>
        <source>Cannot open file for reading: %1 (%2)</source>
        <translation>无法打开文件进行读取：%1（%2）</translation>
    </message>
    <message>
        <location filename="../src/Core/FileSystem/FileSystem.cpp" line="455"/>
        <source>Cannot write file: Path is empty</source>
        <translation>无法写入文件：路径为空</translation>
    </message>
</context>
<context>
    <name>GameDetectService</name>
    <message>
        <location filename="../src/Application/Environment/GameDetectService.cpp" line="49"/>
        <source>Detect Environment</source>
        <translation>检测环境</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameDetectService.cpp" line="89"/>
        <source>Invalid custom Steam path</source>
        <translation>自定义 Steam 路径无效</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameDetectService.cpp" line="103"/>
        <source>No Steam installation detected on this system.</source>
        <translation>未在此系统上检测到 Steam 安装。</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameDetectService.cpp" line="123"/>
        <source>No Steam libraries found.</source>
        <translation>未找到 Steam 库。</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameDetectService.cpp" line="139"/>
        <source>Invalid Steam library path: %1</source>
        <translation>Steam 库路径无效：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameDetectService.cpp" line="177"/>
        <source>Environment detection failed</source>
        <translation>环境检测失败</translation>
    </message>
    <message>
        <source>Cannot detect games with Unknown or Custom type in Steam libraries</source>
        <translation type="vanished">无法在 Steam 库中检测“未知”或“自定义”类型的游戏</translation>
    </message>
    <message>
        <source>No Steam libraries detected on this host</source>
        <translation type="vanished">此主机上未检测到 Steam 库</translation>
    </message>
    <message>
        <source>Game not found in detected Steam libraries</source>
        <translation type="vanished">在检测到的 Steam 库中未找到该游戏</translation>
    </message>
    <message>
        <source>Steam game detection failed</source>
        <translation type="vanished">Steam 游戏检测失败</translation>
    </message>
</context>
<context>
    <name>GameEnvironmentService</name>
    <message>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="186"/>
        <source>Validate %1</source>
        <translation>验证 %1</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="222"/>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="274"/>
        <source>Target path is empty</source>
        <translation>目标路径为空</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="232"/>
        <source>Source 1 validation failed</source>
        <translation>Source 1 校验失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="245"/>
        <source>Validate Source 2</source>
        <translation>验证 Source 2</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="280"/>
        <source>Source 2 validation failed</source>
        <translation>Source 2 校验失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="313"/>
        <source>List Source 2 Addons</source>
        <translation>列出 Source 2 附加内容</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="332"/>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="341"/>
        <location filename="../src/Application/Environment/GameEnvironmentService.cpp" line="350"/>
        <source>VPK signature lease service is unavailable</source>
        <translation>VPK 签名租约服务不可用</translation>
    </message>
</context>
<context>
    <name>GameErrors</name>
    <message>
        <location filename="../src/Domain/Game/GameErrors.h" line="45"/>
        <location filename="../src/Domain/Game/GameErrors.h" line="49"/>
        <source>Unsupported or unrecognised game type</source>
        <translation>不支持或无法识别的游戏类型</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameErrors.h" line="55"/>
        <location filename="../src/Domain/Game/GameErrors.h" line="59"/>
        <source>GameInfo file was not found</source>
        <translation>未找到 GameInfo 文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameErrors.h" line="65"/>
        <location filename="../src/Domain/Game/GameErrors.h" line="69"/>
        <source>Game configuration does not match expected game type</source>
        <translation>游戏配置与预期的游戏类型不匹配</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameErrors.h" line="75"/>
        <location filename="../src/Domain/Game/GameErrors.h" line="79"/>
        <source>Steam AppID does not match expected game</source>
        <translation>Steam AppID 与预期游戏不符</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameErrors.h" line="85"/>
        <location filename="../src/Domain/Game/GameErrors.h" line="89"/>
        <source>Invalid game installation structure</source>
        <translation>游戏安装结构无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameErrors.h" line="95"/>
        <location filename="../src/Domain/Game/GameErrors.h" line="99"/>
        <source>Custom GameInfo is empty and has no valid gameinfo file path</source>
        <translation>自定义 GameInfo 为空且没有有效的 gameinfo 文件路径</translation>
    </message>
</context>
<context>
    <name>GameInfoParser</name>
    <message>
        <location filename="../src/Domain/Game/GameInfoParser.cpp" line="139"/>
        <source>GameInfo file path is invalid or empty</source>
        <translation>GameInfo 文件路径无效或为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInfoParser.cpp" line="141"/>
        <location filename="../src/Domain/Game/GameInfoParser.cpp" line="148"/>
        <source>GameInfo parsing failed</source>
        <translation>GameInfo 解析失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInfoParser.cpp" line="146"/>
        <source>GameInfo file does not exist</source>
        <translation>GameInfo 文件不存在</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInfoParser.cpp" line="156"/>
        <source>Failed to load GameInfo</source>
        <translation>加载 GameInfo 失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInfoParser.cpp" line="170"/>
        <source>GameInfo path hint is invalid</source>
        <translation>GameInfo 路径提示无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInfoParser.cpp" line="179"/>
        <source>Failed to parse GameInfo content</source>
        <translation>解析 GameInfo 内容失败</translation>
    </message>
</context>
<context>
    <name>GameInstallationResolver</name>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="100"/>
        <source>Source 1 directory path is empty or invalid</source>
        <translation>Source 1 目录路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="102"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="109"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="116"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="123"/>
        <source>Source 1 directory resolution failed</source>
        <translation>解析 Source 1 目录失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="107"/>
        <source>Source 1 directory does not exist</source>
        <translation>Source 1 目录不存在</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="114"/>
        <source>Source 1 path is not a directory</source>
        <translation>Source 1 路径不是目录</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="136"/>
        <source>Source 2 directory path is empty or invalid</source>
        <translation>Source 2 目录路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="138"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="145"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="166"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="217"/>
        <source>Source 2 directory resolution failed</source>
        <translation>解析 Source 2 目录失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="143"/>
        <source>Source 2 directory does not exist</source>
        <translation>Source 2 目录不存在</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="164"/>
        <source>Target file is not a Source 2 gameinfo.gi</source>
        <translation>目标文件不是 Source 2 的 gameinfo.gi</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="468"/>
        <source>CS2 base path is invalid or empty</source>
        <translation type="unfinished">CS2 基目录路径无效或为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="475"/>
        <source>CS2 gameinfo.gi not found at %1</source>
        <translation type="unfinished">在 %1 未找到 CS2 gameinfo.gi</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="482"/>
        <source>Failed to parse CS2 gameinfo.gi</source>
        <translation type="unfinished">解析 CS2 gameinfo.gi 失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="534"/>
        <source>Game path is invalid or empty</source>
        <translation type="unfinished">游戏路径无效或为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="557"/>
        <source>gameinfo.txt not found at %1</source>
        <translation type="unfinished">在 %1 未找到 gameinfo.txt</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="564"/>
        <source>Failed to parse gameinfo.txt</source>
        <translation type="unfinished">解析 gameinfo.txt 失败</translation>
    </message>
    <message>
        <source>/gameinfo.gi</source>
        <translation type="vanished">/gameinfo.gi</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="215"/>
        <source>Could not locate gameinfo.gi in Source 2 structure</source>
        <translation>在 Source 2 目录结构中找不到 gameinfo.gi</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="224"/>
        <source>Failed to parse Source 2 gameinfo.gi</source>
        <translation>解析 Source 2 gameinfo.gi 失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="236"/>
        <source>Source 2 gameinfo validation failed</source>
        <translation>Source 2 gameinfo 校验失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="250"/>
        <source>GameInfo path is empty or invalid</source>
        <translation>GameInfo 路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="252"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="259"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="301"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="311"/>
        <source>GameInfo inspection failed</source>
        <translation>检查 GameInfo 失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="257"/>
        <source>GameInfo path does not exist</source>
        <translation>GameInfo 路径不存在</translation>
    </message>
    <message>
        <source>/gameinfo.txt</source>
        <translation type="vanished">/gameinfo.txt</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="299"/>
        <source>No gameinfo.txt or gameinfo.gi found in directory</source>
        <translation>目录中未找到 gameinfo.txt 或 gameinfo.gi</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="309"/>
        <source>GameInfo file not found</source>
        <translation>未找到 GameInfo 文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="321"/>
        <source>Failed to parse GameInfo file</source>
        <translation>解析 GameInfo 文件失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="339"/>
        <source>Directory path is empty or invalid</source>
        <translation>目录路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="341"/>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="348"/>
        <source>Game directory resolution failed</source>
        <translation>解析游戏目录失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameInstallationResolver.cpp" line="346"/>
        <source>Directory does not exist</source>
        <translation>目录不存在</translation>
    </message>
</context>
<context>
    <name>GameInstallationValidator</name>
    <message>
        <source>Target directory path is empty or invalid</source>
        <translation type="vanished">目标目录路径为空或无效</translation>
    </message>
    <message>
        <source>Source 1 validation failed</source>
        <translation type="vanished">Source 1 校验失败</translation>
    </message>
    <message>
        <source>Target directory does not exist</source>
        <translation type="vanished">目标目录不存在</translation>
    </message>
    <message>
        <source>Failed to create installation from resolved Source 1 path</source>
        <translation type="vanished">从解析出的 Source 1 路径创建游戏安装信息失败</translation>
    </message>
    <message>
        <source>Source 2 validation failed</source>
        <translation type="vanished">Source 2 校验失败</translation>
    </message>
    <message>
        <source>Failed to create installation from resolved Source 2 path</source>
        <translation type="vanished">从解析出的 Source 2 路径创建游戏安装信息失败</translation>
    </message>
    <message>
        <source>GameInfo path is empty or invalid</source>
        <translation type="vanished">GameInfo 路径为空或无效</translation>
    </message>
    <message>
        <source>GameInfo inspection failed</source>
        <translation type="vanished">检查 GameInfo 失败</translation>
    </message>
    <message>
        <source>GameInfo path does not exist</source>
        <translation type="vanished">GameInfo 路径不存在</translation>
    </message>
    <message>
        <source>Failed to create installation from inspected GameInfo</source>
        <translation type="vanished">从检查的 GameInfo 创建游戏安装信息失败</translation>
    </message>
    <message>
        <source>Game directory validation failed</source>
        <translation type="vanished">游戏目录校验失败</translation>
    </message>
    <message>
        <source>Failed to create installation from resolved game directory</source>
        <translation type="vanished">从解析出的游戏目录创建游戏安装信息失败</translation>
    </message>
</context>
<context>
    <name>GameSelectorBox</name>
    <message>
        <location filename="../src/qml/cs2importer/components/GameSelectorBox.qml" line="8"/>
        <source>Game</source>
        <translation>游戏</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/GameSelectorBox.qml" line="107"/>
        <source>Press to Select gameinfo.txt</source>
        <translation>点击选择 gameinfo.txt</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/GameSelectorBox.qml" line="107"/>
        <source>Press to Select Game Folder</source>
        <translation>点击选择游戏目录</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/GameSelectorBox.qml" line="128"/>
        <source>Validate Game File</source>
        <translation>校验游戏文件</translation>
    </message>
</context>
<context>
    <name>GameValidator</name>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="16"/>
        <source>Cannot validate against GameType::Unknown</source>
        <translation>无法针对 GameType::Unknown 进行校验</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="25"/>
        <source>Custom GameInfo is empty and has no valid gameinfo file path</source>
        <translation>自定义 GameInfo 为空且没有有效的 gameinfo 文件路径</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="32"/>
        <source>Game definition not found for type</source>
        <translation>未找到该类型的游戏定义</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="79"/>
        <source>GameInfo AppID belongs to another game</source>
        <translation>GameInfo 的 AppID 属于另一款游戏</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="132"/>
        <source>GameInfo does not match expected game type</source>
        <translation>GameInfo 与预期的游戏类型不匹配</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="267"/>
        <source>Game directory path is empty or invalid</source>
        <translation>游戏目录路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="269"/>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="276"/>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="290"/>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="298"/>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="316"/>
        <source>Game directory validation failed</source>
        <translation>游戏目录校验失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="274"/>
        <source>Game directory does not exist</source>
        <translation>游戏目录不存在</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="288"/>
        <source>Path is neither a directory nor a valid custom gameinfo file</source>
        <translation>路径既不是目录也不是有效的自定义 gameinfo 文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/GameValidator.cpp" line="296"/>
        <source>GameInfo file was not found</source>
        <translation>未找到 GameInfo 文件</translation>
    </message>
</context>
<context>
    <name>GameViewModel</name>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="109"/>
        <source>Counter-Strike 2 is Running</source>
        <translation>Counter-Strike 2 正在运行</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="110"/>
        <source>vpk.signatures is currently in use by Counter-Strike 2 or another application.

Please close the occupying application and click Retry, or Exit to quit.</source>
        <translation>vpk.signatures 正被 Counter-Strike 2 或其他程序占用。

请关闭占用该文件的程序后点击“重试”，或点击“退出”。</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="115"/>
        <source>Access Denied</source>
        <translation>访问被拒绝</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="116"/>
        <source>Permission denied when trying to access vpk.signatures:
%1

Please check file permissions or run as administrator.</source>
        <translation>访问 vpk.signatures 时权限被拒绝：
%1

请检查文件权限或以管理员身份运行。</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="121"/>
        <source>File Lease Failed</source>
        <translation>文件租约失败</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="122"/>
        <source>Failed to acquire exclusive lease on vpk.signatures:
%1</source>
        <translation>获取 vpk.signatures 独占租约失败：
%1</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="287"/>
        <source>The selected directory is not a valid installation for the selected game.
Please verify that it contains the expected game files and gameinfo.txt.</source>
        <translation>所选目录不是所选游戏的有效安装。
请确认其中包含预期的游戏文件和 gameinfo.txt。</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="291"/>
        <source>Invalid Source 1 Installation</source>
        <translation>Source 1 安装无效</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="322"/>
        <source>The selected folder is not a valid Source 2 installation.
Please ensure it contains game/csgo/gameinfo.gi or a valid Source 2 game layout.</source>
        <translation>所选文件夹不是有效的 Source 2 安装。
请确认其中包含 game/csgo/gameinfo.gi 或有效的 Source 2 目录结构。</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="326"/>
        <source>Invalid Source 2 Installation</source>
        <translation>Source 2 安装无效</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="342"/>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="358"/>
        <source>Steam Validation Unavailable</source>
        <translation>Steam 校验不可用</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="344"/>
        <source>Could not initiate Steam validation. Make sure Steam is running and the game is installed.</source>
        <translation>无法启动 Steam 校验。请确保 Steam 正在运行且已安装该游戏。</translation>
    </message>
    <message>
        <location filename="../src/UI/ViewModels/GameViewModel.cpp" line="360"/>
        <source>Could not initiate Steam validation for Source 2. Make sure Steam is running and Counter-Strike 2 is installed.</source>
        <translation>无法为 Source 2 启动 Steam 校验。请确保 Steam 正在运行且已安装 Counter-Strike 2。</translation>
    </message>
</context>
<context>
    <name>HeightGenerator</name>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/HeightGenerator.cpp" line="68"/>
        <source>height-from-diffuse requires a valid color image (3-4 channels)</source>
        <translation>从漫反射生成高度需要有效的颜色图像（3-4 通道）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/HeightGenerator.cpp" line="82"/>
        <location filename="../src/Domain/Material/TextureProcess/HeightGenerator.cpp" line="170"/>
        <location filename="../src/Domain/Material/TextureProcess/HeightGenerator.cpp" line="254"/>
        <source>failed to allocate working buffers</source>
        <translation>工作缓冲区分配失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/HeightGenerator.cpp" line="180"/>
        <source>band weights must not all be zero</source>
        <translation>频段权重不能全为零</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/HeightGenerator.cpp" line="233"/>
        <source>height-from-normal requires a valid normal image (3 channels)</source>
        <translation>从法线生成高度需要有效的法线图像（3 通道）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/HeightGenerator.cpp" line="239"/>
        <source>iteration count must be positive</source>
        <translation>迭代数必须为正</translation>
    </message>
</context>
<context>
    <name>ImportContext</name>
    <message>
        <location filename="../src/Workflow/Common/ImportContext.h" line="49"/>
        <source>Operation was cancelled</source>
        <translation>操作已取消</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/ImportContext.h" line="112"/>
        <source>Cancelled before step: %1</source>
        <translation>步骤 %1 开始前已取消</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/ImportContext.h" line="124"/>
        <source>Cancelled during step: %1</source>
        <translation>步骤 %1 执行期间已取消</translation>
    </message>
</context>
<context>
    <name>ImportPrerequisiteService</name>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="70"/>
        <source>Import cancelled before start</source>
        <translation>导入在开始前已取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="82"/>
        <source>Source 1 game directory cannot be empty</source>
        <translation>Source 1 游戏目录不能为空</translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="87"/>
        <source>Source 1 game directory does not exist</source>
        <translation>Source 1 游戏目录不存在</translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="117"/>
        <source>CS2 base directory cannot be empty</source>
        <translation>CS2 根目录不能为空</translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="122"/>
        <source>CS2 base directory does not exist</source>
        <translation>CS2 根目录不存在</translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="131"/>
        <source>Target addon name cannot be empty</source>
        <translation>目标附加内容（Addon）名称不能为空</translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="143"/>
        <source>Could not acquire vpk.signatures lease at &apos;%1&apos;: %2</source>
        <translation>无法获取 &apos;%1&apos; 的 vpk.signatures 租约：%2</translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="146"/>
        <source>Acquired vpk.signatures exclusive lease</source>
        <translation>已获取 vpk.signatures 独占租约</translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="163"/>
        <source>Ensuring VPK asset indices...</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="171"/>
        <source>CS2 VPK index built in memory, but disk persistence failed: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="175"/>
        <source>Could not load CS2 VPK index: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="195"/>
        <source>Source 1 VPK index built in memory, but disk persistence failed: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Application/Common/ImportPrerequisiteService.cpp" line="199"/>
        <source>Could not load Source 1 VPK index: %1</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>KeyValuesDocument</name>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesDocument.cpp" line="26"/>
        <source>Failed to load KeyValues document from %1: %2</source>
        <translation>从 %1 加载 KeyValues 文档失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesDocument.cpp" line="39"/>
        <source>Failed to parse KeyValues string: %1</source>
        <translation>解析 KeyValues 字符串失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesDocument.cpp" line="51"/>
        <source>Failed to parse KeyValues data: %1</source>
        <translation>解析 KeyValues 数据失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesDocument.cpp" line="61"/>
        <source>Path is empty or invalid</source>
        <translation>路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesDocument.cpp" line="67"/>
        <source>File does not exist</source>
        <translation>文件不存在</translation>
    </message>
</context>
<context>
    <name>KeyValuesParser</name>
    <message>
        <source>Unexpected &apos;}&apos; at top level</source>
        <translation type="vanished">顶层出现意外的 &apos;}&apos;</translation>
    </message>
    <message>
        <source>Unexpected &apos;{&apos; without a preceding key</source>
        <translation type="vanished">出现意外的 &apos;{&apos;（缺少前置键名）</translation>
    </message>
    <message>
        <source>KeyValues parsing failed: %1</source>
        <translation type="vanished">KeyValues 解析失败：%1</translation>
    </message>
    <message>
        <source>Expected string token for key</source>
        <translation type="vanished">键名应为字符串标记</translation>
    </message>
    <message>
        <source>Unexpected &apos;{&apos; inside section</source>
        <translation type="vanished">节内部出现意外的 &apos;{&apos;</translation>
    </message>
    <message>
        <source>Unclosed &apos;{&apos; block (reached EOF)</source>
        <translation type="vanished">未闭合的 &apos;{&apos; 块（已到文件末尾）</translation>
    </message>
    <message>
        <source>Unexpected token</source>
        <translation type="vanished">意外的标记</translation>
    </message>
</context>
<context>
    <name>KeyValuesReader</name>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="54"/>
        <source>Failed to read KeyValues input stream</source>
        <translation>读取 KeyValues 输入流失败</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="74"/>
        <source>Unclosed &apos;{&apos; block (reached EOF)</source>
        <translation>未闭合的 &apos;{&apos; 块（已到文件末尾）</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="94"/>
        <source>Unexpected &apos;}&apos; at top level</source>
        <translation>顶层出现意外的 &apos;}&apos;</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="111"/>
        <source>Unexpected &apos;{&apos; without a preceding key</source>
        <translation>出现意外的 &apos;{&apos;（缺少前置键名）</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="116"/>
        <source>Unexpected &apos;{&apos; inside section</source>
        <translation>节内部出现意外的 &apos;{&apos;</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="128"/>
        <source>Expected string token for key</source>
        <translation>键名应为字符串标记</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="187"/>
        <source>Unclosed &apos;{&apos; in property value</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="243"/>
        <source>Unclosed &apos;[&apos; in property value</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="278"/>
        <source>Unexpected token</source>
        <translation>意外的标记</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="286"/>
        <source>readSubtree() requires currentEvent() to be BeginSection</source>
        <translation>readSubtree() 要求 currentEvent() 为 BeginSection</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="317"/>
        <source>Unexpected end of document while reading subtree</source>
        <translation>读取子树时意外到达文档末尾</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="326"/>
        <source>skipCurrentSection() requires currentEvent() to be BeginSection</source>
        <translation>skipCurrentSection() 要求 currentEvent() 为 BeginSection</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesReader.cpp" line="369"/>
        <source>Unexpected event at document root</source>
        <translation>文档根层级出现意外事件</translation>
    </message>
</context>
<context>
    <name>KeyValuesWriter</name>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesWriter.cpp" line="106"/>
        <source>Output device is null</source>
        <translation>输出设备为空</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesWriter.cpp" line="111"/>
        <source>Output device is not open for writing</source>
        <translation>输出设备未以可写模式打开</translation>
    </message>
    <message>
        <location filename="../src/Core/KeyValues/KeyValuesWriter.cpp" line="303"/>
        <source>Failed to write KeyValues output to device</source>
        <translation>向设备写入 KeyValues 输出失败</translation>
    </message>
</context>
<context>
    <name>LogTaskCard</name>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="184"/>
        <source>PENDING</source>
        <translation>等待中</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="185"/>
        <source>RUNNING</source>
        <translation>运行中</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="186"/>
        <source>COMPLETED</source>
        <translation>已完成</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="187"/>
        <source>FAILED</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="188"/>
        <source>CANCELLED</source>
        <translation>已取消</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="189"/>
        <source>SKIPPED</source>
        <translation>已跳过</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="209"/>
        <source>%1 sub-task(s)</source>
        <translation>%1 个子任务</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="218"/>
        <source>%1 log(s)</source>
        <translation>%1 条日志</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="341"/>
        <source>Earlier %1 log line(s) omitted from view. Open the log file for full history.</source>
        <translation>已从视图中省略较早的 %1 行日志，请打开日志文件查看完整记录。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/LogTaskCard.qml" line="461"/>
        <source>Detailed Log</source>
        <translation>详细日志</translation>
    </message>
</context>
<context>
    <name>LogViewModel</name>
    <message>
        <location filename="../src/UI/ViewModels/LogViewModel.cpp" line="804"/>
        <source>General</source>
        <translation>通用</translation>
    </message>
</context>
<context>
    <name>LogWindow</name>
    <message>
        <location filename="../src/qml/cs2importer/LogWindow.qml" line="81"/>
        <source>CS2 IMPORTER - Logs</source>
        <translation>CS2 IMPORTER - 日志</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/LogWindow.qml" line="97"/>
        <source>Open log folder</source>
        <translation>打开日志文件夹</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/LogWindow.qml" line="106"/>
        <source>Expand All</source>
        <translation>全部展开</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/LogWindow.qml" line="115"/>
        <source>Collapse All</source>
        <translation>全部折叠</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/LogWindow.qml" line="124"/>
        <source>Auto-scroll</source>
        <translation>自动滚动</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/LogWindow.qml" line="138"/>
        <source>Tasks: %1 | Messages: %2</source>
        <translation>任务：%1 | 消息：%2</translation>
    </message>
</context>
<context>
    <name>Lzma1Decoder</name>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="329"/>
        <source>Invalid LZMA1 properties header</source>
        <translation>无效的 LZMA1 属性头</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="335"/>
        <source>LZMA uncompressed size exceeds safety limit</source>
        <translation>LZMA 解压后大小超出安全限制</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="348"/>
        <source>LZMA1 compressed stream is truncated</source>
        <translation>LZMA1 压缩流已截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="373"/>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="422"/>
        <source>Unexpected end of LZMA1 stream</source>
        <translation>LZMA1 压缩流意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="389"/>
        <source>Unexpected end of LZMA1 literal stream</source>
        <translation>LZMA1 字面量流意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="396"/>
        <source>Invalid LZMA1 match distance in literal state</source>
        <translation>字面量状态下的 LZMA1 匹配距离无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="406"/>
        <source>Unexpected end of LZMA1 matched literal stream</source>
        <translation>LZMA1 匹配字面量流意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="434"/>
        <source>Unexpected end of LZMA1 match length</source>
        <translation>LZMA1 匹配长度解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="443"/>
        <source>Unexpected end of LZMA1 position slot</source>
        <translation>LZMA1 位置槽位解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="456"/>
        <source>Unexpected end of LZMA1 distance bits</source>
        <translation>LZMA1 距离比特解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="466"/>
        <source>Unexpected end of LZMA1 direct distance bits</source>
        <translation>LZMA1 直接距离比特解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="473"/>
        <source>Unexpected end of LZMA1 align bits</source>
        <translation>LZMA1 对齐比特解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="484"/>
        <source>LZMA1 match distance exceeds decoded output</source>
        <translation>LZMA1 匹配距离超出已解码输出</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="492"/>
        <source>Unexpected end of LZMA1 repG0 flag</source>
        <translation>LZMA1 repG0 标志解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="499"/>
        <source>Unexpected end of LZMA1 rep0Long flag</source>
        <translation>LZMA1 rep0Long 标志解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="505"/>
        <source>Invalid LZMA1 short-rep distance</source>
        <translation>无效的 LZMA1 短重复距离</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="515"/>
        <source>Unexpected end of LZMA1 repG1 flag</source>
        <translation>LZMA1 repG1 标志解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="524"/>
        <source>Unexpected end of LZMA1 repG2 flag</source>
        <translation>LZMA1 repG2 标志解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="540"/>
        <source>Unexpected end of LZMA1 rep length</source>
        <translation>LZMA1 重复长度解码意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="548"/>
        <source>LZMA1 back-reference distance exceeds decoded output</source>
        <translation>LZMA1 回溯距离超出已解码输出</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="552"/>
        <source>LZMA1 match length exceeds expected uncompressed size</source>
        <translation>LZMA1 匹配长度超出预期解压大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="562"/>
        <source>LZMA1 stream ended before reaching expected uncompressed size</source>
        <translation>LZMA1 流在达到预期解压大小前结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="574"/>
        <source>Valve LZMA data is shorter than the 17-byte header</source>
        <translation>Valve LZMA 数据短于 17 字节头部</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="580"/>
        <source>Invalid Valve LZMA magic signature</source>
        <translation>无效的 Valve LZMA 魔数签名</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/Internal/Lzma1Decoder.cpp" line="590"/>
        <source>Valve LZMA uncompressed size exceeds safety limit</source>
        <translation>Valve LZMA 解压后大小超出安全限制</translation>
    </message>
</context>
<context>
    <name>Main</name>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="18"/>
        <source>CS2 IMPORTER</source>
        <translation>CS2 IMPORTER</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="94"/>
        <source>Alert</source>
        <translation>提示</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="100"/>
        <source>Counter-Strike 2 is Running</source>
        <translation>Counter-Strike 2 正在运行</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="101"/>
        <source>vpk.signatures is currently in use by Counter-Strike 2 or another application.

Please close Counter-Strike 2 before using CS2 Importer.</source>
        <translation>vpk.signatures 正被 Counter-Strike 2 或其他程序占用。

请在使用 CS2 Importer 前关闭 Counter-Strike 2。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="120"/>
        <source>Confirm Game Validation</source>
        <translation>确认游戏校验</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="121"/>
        <source>Validating game files through Steam is only needed if you are certain there are corrupted or missing game files.

Do you want to proceed?</source>
        <translation>只有在确信游戏文件存在损坏或缺失时，才需要通过 Steam 校验游戏文件。

是否继续？</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="154"/>
        <source>Select Source 1 Game Folder</source>
        <translation>选择 Source 1 游戏目录</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="164"/>
        <source>Select gameinfo.txt</source>
        <translation>选择 gameinfo.txt</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="175"/>
        <source>Select Source 2 Game Folder</source>
        <translation>选择 Source 2 游戏目录</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="195"/>
        <location filename="../src/qml/cs2importer/Main.qml" line="231"/>
        <location filename="../src/qml/cs2importer/Main.qml" line="316"/>
        <source>Select VMF or BSP Map Files</source>
        <translation>选择 VMF 或 BSP 地图文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="209"/>
        <source>Select Source 1 MDL Model Files</source>
        <translation>选择 Source 1 MDL 模型文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="223"/>
        <source>Select Model Folder</source>
        <translation>选择模型文件夹</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="251"/>
        <source>Select Source 1 PCF Particle Files</source>
        <translation>选择 Source 1 PCF 粒子文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="265"/>
        <source>Select Particle Folder</source>
        <translation>选择粒子文件夹</translation>
    </message>
    <message>
        <source>Select Source 1 VMT Material Files</source>
        <translation type="vanished">选择 Source 1 VMT 材质文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="305"/>
        <source>Select Material Folder</source>
        <translation>选择材质文件夹</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="335"/>
        <source>No Matching Files Found</source>
        <translation>未找到匹配文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="336"/>
        <source>No %1 files were found in the selected folder or dropped items.</source>
        <translation>所选文件夹或拖入项目中未找到任何 %1 文件。</translation>
    </message>
    <message>
        <source>Select VMF or BSP Map File</source>
        <translation type="vanished">选择 VMF 或 BSP 地图文件</translation>
    </message>
    <message>
        <source>Select Source 1 MDL Model File</source>
        <translation type="vanished">选择 Source 1 MDL 模型文件</translation>
    </message>
    <message>
        <source>Select Source 1 PCF Particle File</source>
        <translation type="vanished">选择 Source 1 PCF 粒子文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="273"/>
        <source>Select BSP Map Files</source>
        <translation>选择 BSP 地图文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="289"/>
        <source>Select Material Files</source>
        <translation>选择材质文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="367"/>
        <source>Map</source>
        <translation>地图</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="374"/>
        <source>Model</source>
        <translation>模型</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="381"/>
        <source>Particle</source>
        <translation>粒子</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="388"/>
        <source>Material</source>
        <translation>材质</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="404"/>
        <source>Source 1 Game</source>
        <translation>Source 1 游戏</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="441"/>
        <source>Counter-Strike 2</source>
        <translation>Counter-Strike 2</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="468"/>
        <source>ADDON NAME:</source>
        <translation>ADDON 名称：</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="531"/>
        <source>Addon Name</source>
        <translation>Addon 名称</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="574"/>
        <source>NEW</source>
        <translation>新建</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="667"/>
        <location filename="../src/qml/cs2importer/Main.qml" line="670"/>
        <source>Theme:System</source>
        <translation>主题：跟随系统</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="668"/>
        <source>Theme:Light</source>
        <translation>主题：浅色</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="669"/>
        <source>Theme:Dark</source>
        <translation>主题：深色</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="684"/>
        <source>Check Update</source>
        <translation>检查更新</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="702"/>
        <source>v%1</source>
        <translation>v%1</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/Main.qml" line="716"/>
        <source>LOG</source>
        <translation>日志</translation>
    </message>
</context>
<context>
    <name>MainController</name>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="136"/>
        <source>Task in Progress</source>
        <translation>任务进行中</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="137"/>
        <source>An operation is currently executing. You cannot change tabs until the current operation completes.</source>
        <translation>当前有操作正在执行。在该操作完成前无法切换标签页。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="191"/>
        <source>Feature in Development</source>
        <translation>功能开发中</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="192"/>
        <source>Import execution will be connected in the upcoming Workflow integration stage.</source>
        <translation>导入执行将在后续的 Workflow 集成阶段接入。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="206"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="282"/>
        <source>Particle import service is not available.</source>
        <translation>粒子导入服务不可用。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="308"/>
        <source>Particle Import Completed with Warnings</source>
        <translation>粒子导入完成（包含警告）</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="309"/>
        <source>Particle Import Complete</source>
        <translation>粒子导入完成</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="313"/>
        <source>All particles were successfully imported and compiled.</source>
        <translation>所有粒子已成功导入并编译。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="318"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="718"/>
        <source>Import Cancelled</source>
        <translation>导入已取消</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="319"/>
        <source>Particle import was cancelled by user.</source>
        <translation>粒子导入已被用户取消。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="285"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="323"/>
        <source>Particle Import Failed</source>
        <translation>粒子导入失败</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="325"/>
        <source>An error occurred during particle import.</source>
        <translation>粒子导入过程中发生错误。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="205"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="231"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="344"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="372"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="589"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="617"/>
        <source>Map Scan Failed</source>
        <translation>地图扫描失败</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="233"/>
        <source>Failed to scan particles from the selected BSP map file(s).</source>
        <translation>从所选 BSP 地图文件扫描粒子失败。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="241"/>
        <source>No Particles Found</source>
        <translation>未找到粒子</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="242"/>
        <source>No particle manifest (*_particles.txt) or embedded .pcf files were found in the selected BSP map file(s).</source>
        <translation>在所选 BSP 地图文件中未找到粒子清单（*_particles.txt）或内嵌 .pcf 文件。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="345"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="409"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="512"/>
        <source>Material conversion service is not available.</source>
        <translation>材质转换服务不可用。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="374"/>
        <source>Failed to scan materials from the selected map file(s).</source>
        <translation>无法从所选地图文件中扫描材质。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="391"/>
        <source>No Materials Found</source>
        <translation>未找到材质</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="392"/>
        <source>No importable materials or skyboxes were found in the selected map file(s).</source>
        <translation>在所选地图文件中未找到可导入的材质或天空盒。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="408"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="434"/>
        <source>Material Scan Failed</source>
        <translation>材质扫描失败</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="436"/>
        <source>Failed to scan the selected material files or folders.</source>
        <translation>扫描所选材质文件或文件夹失败。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="444"/>
        <source>No Matching Files Found</source>
        <translation>未找到匹配文件</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="445"/>
        <source>No .vmt files or legacy_import .vmat files were found in the selected files or folder.</source>
        <translation>在所选文件或文件夹中未找到 .vmt 文件或含 legacy_import 的常规 .vmat 文件。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="517"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="571"/>
        <source>Material Conversion Failed</source>
        <translation>材质转换失败</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="540"/>
        <source>Material Conversion Completed with Warnings</source>
        <translation>材质转换完成（含警告）</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="541"/>
        <source>Material Conversion Complete</source>
        <translation>材质转换完成</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="543"/>
        <source>Converted materials: %1
Converted skyboxes: %2
Compiled: %3
Skipped (native CS2): %4
Skipped (unsupported): %5
Failed: %6</source>
        <translation>已转换材质：%1
已转换天空盒：%2
已编译：%3
已跳过（CS2 原生）：%4
已跳过（不支持）：%5
失败：%6</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="552"/>
        <source>Converted: %1
Compiled: %2
Skipped (native CS2): %3
Skipped (unsupported): %4
Failed: %5</source>
        <translation>已转换：%1
已编译：%2
已跳过（CS2 原生）：%3
已跳过（不支持）：%4
失败：%5</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="563"/>
        <source>Conversion Cancelled</source>
        <translation>转换已取消</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="564"/>
        <source>Material conversion was cancelled by user.</source>
        <translation>材质转换已被用户取消。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="567"/>
        <source>An error occurred during material conversion.</source>
        <translation>材质转换过程中发生错误。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="590"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="678"/>
        <source>Model import service is not available.</source>
        <translation>模型导入服务不可用。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="619"/>
        <source>Failed to scan models from the selected map file(s).</source>
        <translation>从所选地图文件扫描模型失败。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="627"/>
        <source>No Models Found</source>
        <translation>未找到模型</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="628"/>
        <source>No importable models were found in the selected map file(s).</source>
        <translation>在所选地图文件中未找到可导入的模型。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="683"/>
        <location filename="../src/UI/Controllers/MainController.cpp" line="726"/>
        <source>Model Import Failed</source>
        <translation>模型导入失败</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="705"/>
        <source>Model Import Completed with Warnings</source>
        <translation>模型导入完成（含警告）</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="706"/>
        <source>Model Import Complete</source>
        <translation>模型导入完成</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="707"/>
        <source>Converted models: %1
Converted materials: %2
Compiled: %3
Skipped (native CS2): %4
Failed: %5</source>
        <translation>已转换模型：%1
已转换材质：%2
已编译：%3
已跳过（CS2 原生）：%4
失败：%5</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="719"/>
        <source>Model import was cancelled by user.</source>
        <translation>模型导入已被用户取消。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="722"/>
        <source>An error occurred during model import.</source>
        <translation>模型导入过程中发生错误。</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="760"/>
        <source>Check for Updates</source>
        <translation>检查更新</translation>
    </message>
    <message>
        <location filename="../src/UI/Controllers/MainController.cpp" line="761"/>
        <source>You are currently running the latest development version (v%1).</source>
        <translation>当前已是最新开发版本（v%1）。</translation>
    </message>
</context>
<context>
    <name>MapAssetScanner</name>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="396"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="435"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="557"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="792"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="822"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="853"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="887"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="906"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="925"/>
        <source>Map material scan was cancelled</source>
        <translation>地图材质扫描已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="401"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="626"/>
        <source>Skipping cyclic func_instance reference: %1</source>
        <translation>已跳过循环引用的 func_instance：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="414"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="639"/>
        <source>Failed to open VMF file: %1</source>
        <translation>无法打开 VMF 文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="443"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="471"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="484"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="497"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="507"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="668"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="691"/>
        <source>Failed to parse VMF file &apos;%1&apos;: %2</source>
        <translation>解析 VMF 文件“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="561"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="735"/>
        <source>Reached maximum func_instance recursion depth (%1) at &apos;%2&apos;</source>
        <translation>在“%2”处达到 func_instance 最大递归深度（%1）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="571"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="745"/>
        <source>Could not locate func_instance VMF &apos;%1&apos; referenced by &apos;%2&apos;</source>
        <translation>无法找到“%2”引用的 func_instance 文件“%1”</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="595"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="769"/>
        <source>Failed to scan func_instance VMF &apos;%1&apos;: %2</source>
        <translation>扫描 func_instance 文件“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="621"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="660"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="731"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="944"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="974"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1005"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1038"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1057"/>
        <source>Map model scan was cancelled</source>
        <translation>地图模型扫描已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="797"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="949"/>
        <source>Map file does not exist: %1</source>
        <translation>地图文件不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="811"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="963"/>
        <source>Unsupported map file format (expected .vmf or .bsp): %1</source>
        <translation>不支持的地图文件格式（仅支持 .vmf 或 .bsp）：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="827"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="979"/>
        <source>VMF file does not exist: %1</source>
        <translation>VMF 文件不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="858"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1010"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1163"/>
        <source>BSP file does not exist: %1</source>
        <translation>BSP 文件不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1121"/>
        <source>Partial parse warning in &apos;%1&apos;: %2</source>
        <translation>“%1”部分解析警告：%2</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1158"/>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1228"/>
        <source>Map particle scan was cancelled</source>
        <translation>地图粒子扫描已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1171"/>
        <source>Only BSP map files are supported for particle scanning: %1</source>
        <translation>粒子扫描仅支持 BSP 地图文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Map/MapAssetScanner.cpp" line="1236"/>
        <source>Failed to read embedded manifest &apos;%1&apos;: %2</source>
        <translation>读取内嵌清单“%1”失败：%2</translation>
    </message>
</context>
<context>
    <name>MapTab</name>
    <message>
        <source>Source 1 Game</source>
        <translation type="vanished">Source 1 游戏</translation>
    </message>
    <message>
        <source>Counter-Strike 2</source>
        <translation type="vanished">Counter-Strike 2</translation>
    </message>
    <message>
        <source>Select VMF/BSP</source>
        <translation type="vanished">选择 VMF/BSP</translation>
    </message>
    <message>
        <source>ADDON NAME:</source>
        <translation type="vanished">ADDON 名称：</translation>
    </message>
    <message>
        <source>Addon Name</source>
        <translation type="vanished">Addon 名称</translation>
    </message>
    <message>
        <source>NEW</source>
        <translation type="vanished">新建</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="32"/>
        <source>MAP FILES</source>
        <translation>地图文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="48"/>
        <source>OPTIONS</source>
        <translation>选项</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="78"/>
        <source>Clean Unnecessary Faces (-usebsp)</source>
        <translation>清理多余面（-usebsp）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="80"/>
        <source>Runs the map through a special VBSP process to generate clean map geometry from brushes, removing hidden faces and stitching edges for easier editing in Hammer.
• Preserves world (vis) and func_detail brushes for Source 2 compatibility.
• Merges all func_instances into world geometry.
• Note: Final geometry will be triangulated.</source>
        <translation>通过特殊的 VBSP 流程从笔刷生成干净的地图几何体，移除隐藏面并缝合边缘，便于在 Hammer 中编辑。
• 为兼容 Source 2，保留 world（vis）与 func_detail 笔刷。
• 将所有 func_instance 合并进世界几何体。
• 注意：最终几何体将被三角化。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="87"/>
        <source>Preserve func_instance Sub-maps (-usebsp_nomergeinstances)</source>
        <translation>保留 func_instance 子地图（-usebsp_nomergeinstances）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="90"/>
        <source>Generates clean map geometry while preserving func_instance sub-maps as separate entities instead of merging them into world geometry.
• Takes longer as it runs through the import process twice.
• Final geometry will be triangulated.
• Requires Clean Unnecessary Faces (-usebsp) to be enabled.</source>
        <translation>生成干净的地图几何体，同时将 func_instance 子地图保留为独立实体，而不合并进世界几何体。
• 导入流程会执行两遍，耗时更长。
• 最终几何体将被三角化。
• 需要启用“清理多余面（-usebsp）”。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="97"/>
        <source>Keep func_detail as func_brush</source>
        <translation>将 func_detail 保留为 func_brush</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="99"/>
        <source>Converts Source 1 func_detail brushes into separate func_brush entities instead of baking them into static world geometry.</source>
        <translation>将 Source 1 的 func_detail 笔刷转换为独立的 func_brush 实体，而不是烘焙进静态世界几何体。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="106"/>
        <source>Skip Dependencies (Map Geometry Only)</source>
        <translation>跳过依赖（仅地图几何体）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="108"/>
        <source>Generates only the .vmap map structure, skipping model, material, texture, and sound extraction to accelerate conversion for quick testing.</source>
        <translation>仅生成 .vmap 地图结构，跳过模型、材质、贴图和声音提取，以加速转换，便于快速测试。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="126"/>
        <source>START</source>
        <translation>开始</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MapTab.qml" line="150"/>
        <source>STOP</source>
        <translation>停止</translation>
    </message>
</context>
<context>
    <name>MaterialConvertWorkflow</name>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="420"/>
        <source>Skipping rollback cleanup of file outside destination directory: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="430"/>
        <source>Failed to remove newly created artifact during rollback: %1 (%2)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="438"/>
        <source>Rolled back %1 newly created file(s)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="637"/>
        <source>Destination path traverses outside content directory: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="787"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1000"/>
        <source>VTF texture not found: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="501"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="517"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="531"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="806"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="966"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1023"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1243"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1379"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1614"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1760"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1813"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1852"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2103"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2985"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3051"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3091"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3316"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3433"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3503"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3521"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3540"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3560"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3577"/>
        <source>Material conversion was cancelled</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="547"/>
        <source>Unable to open embedded pack archive &apos;%1&apos; (%2); falling back to Source 1 search targets</source>
        <translation>无法打开内嵌归档“%1”（%2），将回退至 Source 1 搜索路径查找</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="840"/>
        <source>Unsupported texture export flavor</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1114"/>
        <source>Explicit sprite material &apos;%1&apos; is missing $basetexture</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1134"/>
        <source>Failed to locate VTF &apos;%1&apos; for explicit sprite &apos;%2&apos;</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1151"/>
        <source>Failed to read VTF header &apos;%1&apos; for sprite &apos;%2&apos;: %3</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1176"/>
        <source>Failed to decode sheet VTF &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1250"/>
        <source>Failed to decode frame %1 of sprite VTF &apos;%2&apos;: %3</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1311"/>
        <source>Failed to decode sprite VTF &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1384"/>
        <source>Empty material relative path specified</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1397"/>
        <source>Failed to read material &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1407"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2118"/>
        <source>Skipping &apos;%1&apos;: already shipped natively in CS2</source>
        <translation>已跳过“%1”：CS2 原生已内置该材质</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1414"/>
        <source>Material VMT not found: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1428"/>
        <source>Failed to parse VMT &apos;%1&apos;: %2</source>
        <translation type="unfinished">解析 VMT“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1466"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2205"/>
        <source>Subrect &apos;%1&apos; has invalid or cyclic $material reference: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1483"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2222"/>
        <source>Subrect &apos;%1&apos; parent material not found: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1498"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2237"/>
        <source>Failed to parse parent VMT &apos;%1&apos; for subrect &apos;%2&apos;: %3</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1521"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1583"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2259"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2378"/>
        <source>Skipping &apos;%1&apos;: Skybox, Sprite, and SpriteCard materials are not supported in regular material conversion</source>
        <translation>已跳过“%1”：常规材质转换不支持 Skybox、Sprite 与 SpriteCard 材质</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1571"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2366"/>
        <source>Skipping &apos;%1&apos;: material cannot be translated to a CS2 shader</source>
        <translation>已跳过“%1”：该材质无法转换为 CS2 着色器</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1633"/>
        <source>Failed to export animated atlas &apos;%1&apos; (role &apos;%2&apos;) for &apos;%3&apos;: %4</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1661"/>
        <source>Failed to export texture &apos;%1&apos; (role &apos;%2&apos;) for &apos;%3&apos;: %4</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1676"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2946"/>
        <source>Skipping &apos;%1&apos;: %2</source>
        <translation>已跳过“%1”：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1685"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2955"/>
        <source>Failed to build .vmat for &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1698"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2967"/>
        <source>Failed to write .vmat &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1842"/>
        <source>MKS sequence file contains no frames: %1</source>
        <translation>MKS 序列帧文件不包含任何帧：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1858"/>
        <source>MKS sequence frame &apos;%1&apos; not found for &apos;%2&apos;</source>
        <translation>未找到“%2”引用的 MKS 帧图片“%1”</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1950"/>
        <source>Roughness texture &apos;%1&apos; not found for &apos;%2&apos;; falling back to physical baseline constant</source>
        <translation>未找到“%2”引用的粗糙度贴图“%1”，已回退为物理基线常量</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1974"/>
        <source>Failed to read roughness texture &apos;%1&apos; for &apos;%2&apos; (%3); falling back to physical baseline constant</source>
        <translation>读取“%2”的粗糙度贴图“%1”失败（%3），已回退为物理基线常量</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="1988"/>
        <source>Failed to remap roughness texture &apos;%1&apos; for &apos;%2&apos;: %3</source>
        <translation>重映射“%2”的粗糙度贴图“%1”失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2004"/>
        <source>Failed to write remapped roughness texture &apos;%1&apos; for &apos;%2&apos;: %3</source>
        <translation>写入“%2”重映射后的粗糙度贴图“%1”失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2024"/>
        <source>Failed to reuse roughness texture &apos;%1&apos; for &apos;%2&apos;: %3</source>
        <translation>复用“%2”的粗糙度贴图“%1”失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2108"/>
        <source>Empty VMAT relative path specified</source>
        <translation>指定的 VMAT 相对路径为空</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2126"/>
        <source>Source VMAT file not found: %1</source>
        <translation>未找到源 VMAT 文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2147"/>
        <source>Failed to read VMAT &apos;%1&apos;: %2</source>
        <translation>读取 VMAT“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2160"/>
        <source>Skipping &apos;%1&apos;: VMAT does not contain a valid legacy_import block</source>
        <translation>跳过“%1”：VMAT 不包含有效的 legacy_import 块</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2180"/>
        <source>Failed to parse legacy VMAT &apos;%1&apos;: %2</source>
        <translation>解析旧版 VMAT“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2404"/>
        <source>Primary texture slot &apos;%1&apos; is missing in VMAT &apos;%2&apos; (source shader: %3)</source>
        <translation>VMAT“%2”缺少主贴图槽位“%1”（源着色器：%3）</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2426"/>
        <source>Primary texture slot &apos;%1&apos; has an empty path in VMAT &apos;%2&apos;</source>
        <translation>VMAT“%2”的主贴图槽位“%1”路径为空</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2448"/>
        <source>Primary texture &apos;%1&apos; (role &apos;%2&apos;) referenced by VMAT &apos;%3&apos; was not found on disk</source>
        <translation>磁盘上未找到 VMAT“%3”引用的主贴图“%1”（槽位：%2）</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2457"/>
        <source>Auxiliary texture &apos;%1&apos; (role &apos;%2&apos;) referenced by VMAT &apos;%3&apos; was not found; degrading gracefully</source>
        <translation>未找到 VMAT“%3”引用的副贴图“%1”（槽位：%2），已安全降级处理</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2473"/>
        <source>Failed to build animated atlas from MKS &apos;%1&apos; for VMAT &apos;%2&apos;: %3</source>
        <translation>从“%2”的 MKS 文件“%1”构建动画图集失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2498"/>
        <source>Failed to prepare primary texture &apos;%1&apos; for VMAT &apos;%2&apos;: %3</source>
        <translation>准备“%2”的主贴图“%1”失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2507"/>
        <source>Failed to prepare auxiliary texture &apos;%1&apos; (role &apos;%2&apos;) for VMAT &apos;%3&apos;: %4</source>
        <translation>准备“%3”的副贴图“%1”（槽位：%2）失败：%4</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2558"/>
        <source>Translucency texture is missing for &apos;%1&apos;; continuing without separate alpha mask</source>
        <translation>“%1”缺少透明遮罩贴图，将在不带独立 Alpha 遮罩的情况下继续</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2689"/>
        <source>Detail texture is missing in &apos;%1&apos;; skipping detail layer</source>
        <translation>“%1”缺少细节贴图，已跳过细节层</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2738"/>
        <source>Self-illum mask texture is missing in &apos;%1&apos;; falling back to default full-bright mask</source>
        <translation>“%1”缺少自发光遮罩贴图，已回退为默认全亮遮罩</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2754"/>
        <source>Detail texture is missing in &apos;%1&apos;; disabling detail texture feature</source>
        <translation>“%1”缺少细节贴图，已关闭细节贴图特性</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="2990"/>
        <source>Empty explicit sprite VMT path specified</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3003"/>
        <source>Failed to read sprite VMT &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3013"/>
        <source>Skipping sprite &apos;%1&apos;: already shipped natively in CS2</source>
        <translation>已跳过精灵材质“%1”：CS2 原生已内置该资源</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3020"/>
        <source>Explicit sprite VMT not found: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3034"/>
        <source>Failed to parse sprite VMT &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3056"/>
        <source>Empty skybox name specified</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3069"/>
        <source>Skipping skybox &apos;%1&apos;: already shipped natively in CS2</source>
        <translation>已跳过天空盒“%1”：CS2 原生已内置该资源</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3102"/>
        <source>Skybox &apos;%1&apos; is missing face VMT: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3115"/>
        <source>Failed to parse skybox face VMT &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3202"/>
        <source>Failed to decode any texture for skybox face &apos;%1&apos;</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3214"/>
        <source>No valid skybox faces were found for skybox &apos;%1&apos;</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3231"/>
        <source>Failed to build skybox cubemap &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3242"/>
        <source>Failed to write skybox texture &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3253"/>
        <source>Failed to write skybox .vmat &apos;%1&apos;: %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3331"/>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3362"/>
        <source>Included parent VMT not found: %1</source>
        <translation>未找到引用的父级 VMT：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3441"/>
        <source>Destination content directory is empty</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3447"/>
        <source>CS2 base directory is required when compiling resources</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3458"/>
        <source>No materials, sprites, or skyboxes were specified for conversion</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3491"/>
        <source>Starting material conversion (%1 material(s), %2 sprite(s), %3 skybox(es))</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3587"/>
        <source>Compiling %1 generated material/texture resource(s)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3624"/>
        <source>Resource compilation failed: %1</source>
        <translation type="unfinished">资源编译失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3640"/>
        <source>Material conversion completed: %1 material(s), %2 sprite(s), %3 skybox(es), %4 skipped native, %5 skipped unsupported, %6 failed, %7 compiled</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Material/MaterialConvertWorkflow.cpp" line="3653"/>
        <source>Material conversion completed</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>MaterialProxyCompiler</name>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="1576"/>
        <source>Division by zero in Divide proxy guarded to 0.0</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="1589"/>
        <source>Modulo by zero in Modulo proxy guarded to 0.0</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="1806"/>
        <source>Entity-driven frame proxy &apos;%1&apos; mapped to scripted F_TEXTURE_ANIMATION_MODE 2 with fallback 0.0</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="1822"/>
        <source>Unsupported runtime/gameplay proxy &apos;%1&apos; skipped; keeping static initial value</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="1832"/>
        <source>Dynamic parameter &apos;%1&apos; is not supported by target shader and was omitted</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="1864"/>
        <source>Transform &apos;%1&apos; was tainted by an unsupported proxy; keeping static initial value</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="1973"/>
        <source>Color parameter &apos;%1&apos; was tainted by an unsupported proxy; keeping static initial value</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="2017"/>
        <source>Scalar parameter &apos;%1&apos; was tainted by an unsupported proxy; keeping static initial value</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="2059"/>
        <source>Frame animation is not supported by target shader; skipping F_TEXTURE_ANIMATION</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialProxyCompiler.cpp" line="2090"/>
        <source>Frame parameter &apos;%1&apos; was tainted by an unsupported proxy; keeping static frame 0</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>MaterialTab</name>
    <message>
        <source>Source 1 Game</source>
        <translation type="vanished">Source 1 游戏</translation>
    </message>
    <message>
        <source>Counter-Strike 2</source>
        <translation type="vanished">Counter-Strike 2</translation>
    </message>
    <message>
        <source>ADDON NAME:</source>
        <translation type="vanished">ADDON 名称：</translation>
    </message>
    <message>
        <source>Addon Name</source>
        <translation type="vanished">Addon 名称</translation>
    </message>
    <message>
        <source>NEW</source>
        <translation type="vanished">新建</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MaterialTab.qml" line="117"/>
        <source>MATERIAL FILES</source>
        <translation>材质文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MaterialTab.qml" line="123"/>
        <source>Import referenced materials and skyboxes from VMF or BSP map files</source>
        <translation>从 VMF 或 BSP 地图文件导入引用的材质与天空盒</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MaterialTab.qml" line="153"/>
        <source>OPTIONS</source>
        <translation>选项</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MaterialTab.qml" line="185"/>
        <source>Overwrite CS2 Native Materials</source>
        <translation>覆盖 CS2 原版材质</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MaterialTab.qml" line="187"/>
        <source>Converts selected VMT or legacy VMAT files even if Counter-Strike 2 already ships a native material at the same relative path.</source>
        <translation>即使 Counter-Strike 2 在相同相对路径下已内置原生材质，仍然转换所选的 VMT 或旧版 VMAT 文件。</translation>
    </message>
    <message>
        <source>Converts selected VMT files even if Counter-Strike 2 already ships a native material at the same relative path.</source>
        <translation type="vanished">即使 Counter-Strike 2 已在相同相对路径下自带原版材质，仍然强制转换所选 VMT 文件。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MaterialTab.qml" line="206"/>
        <source>START</source>
        <translation>开始</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/MaterialTab.qml" line="242"/>
        <source>STOP</source>
        <translation>停止</translation>
    </message>
</context>
<context>
    <name>MaterialTextureSynthesizer</name>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="89"/>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="196"/>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="227"/>
        <source>source image is null or has invalid dimensions</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="98"/>
        <source>failed to convert source image to RGBA8888</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="155"/>
        <source>failed to allocate RGB888 color image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="204"/>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="827"/>
        <source>failed to allocate grayscale mask image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="232"/>
        <source>subrect width and height must be positive</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="247"/>
        <source>subrect lies completely outside source image bounds</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="254"/>
        <source>failed to crop subrect from source image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="265"/>
        <source>failed to normalize cropped subrect image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="298"/>
        <source>failed to allocate tinted output image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="335"/>
        <source>base texture is null or has invalid dimensions</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="340"/>
        <source>secondary texture is null or has invalid dimensions</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="365"/>
        <source>failed to allocate combined texture buffers</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="486"/>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="575"/>
        <source>failed to allocate roughness output image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="530"/>
        <source>failed to allocate remapped roughness output image</source>
        <translation>分配重映射粗糙度输出图像失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="709"/>
        <source>failed to allocate normal output image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="785"/>
        <source>failed to allocate flipped normal image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="890"/>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="932"/>
        <source>failed to allocate metalness output image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="971"/>
        <source>frame list is empty</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="976"/>
        <source>maximum atlas dimension must be positive</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="983"/>
        <source>animation frame is null or has invalid dimensions</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="1007"/>
        <source>grid dimensions exceed maximum atlas dimension</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="1031"/>
        <source>failed to allocate color atlas image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="1041"/>
        <source>failed to allocate alpha atlas image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTextureSynthesizer.cpp" line="1063"/>
        <source>failed to scale animation frame for atlas</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>MaterialTranslator</name>
    <message>
        <location filename="../src/Domain/Material/MaterialTranslator.cpp" line="668"/>
        <source>Material has an empty shader name; skipping.</source>
        <translation>材质着色器名称为空；已跳过。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTranslator.cpp" line="675"/>
        <source>Unresolved Patch VMT requires include flattening before translation; skipping raw patch.</source>
        <translation>未展平的 Patch VMT 需先解析 include 继承链才能转换；已跳过原始 Patch。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTranslator.cpp" line="682"/>
        <source>Subrect VMT requires expanding $material before translation; skipping raw subrect.</source>
        <translation>Subrect VMT 需先展开 $material 才能转换；已跳过原始 Subrect。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTranslator.cpp" line="814"/>
        <source>Source 1 shader &apos;%1&apos; has no dedicated CS2 mapping; falling back to csgo_complex.vfx.</source>
        <translation>Source 1 着色器“%1”无专用 CS2 映射；自动回退至 csgo_complex.vfx。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTranslator.cpp" line="907"/>
        <source>$bumptransform scale differs from $basetexturetransform and is not independently supported by csgo_environment.vfx.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTranslator.cpp" line="1262"/>
        <source>Material is marked as Skip; no .vmat generated.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTranslator.cpp" line="1268"/>
        <source>Material targets an explicit .vtex asset; no .vmat generated.</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/MaterialTranslator.cpp" line="1278"/>
        <source>Target shader filename is empty.</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>MetallicGenerator</name>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/MetallicGenerator.cpp" line="49"/>
        <source>metallic generation requires a valid color image (3-4 channels)</source>
        <translation>金属度生成需要有效的颜色图像（3-4 通道）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/MetallicGenerator.cpp" line="75"/>
        <source>HSL weights must not all be zero</source>
        <translation>HSL 权重不能全为零</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/MetallicGenerator.cpp" line="88"/>
        <source>failed to allocate working buffers</source>
        <translation>工作缓冲区分配失败</translation>
    </message>
</context>
<context>
    <name>ModelFbxWriter</name>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="307"/>
        <source>Binary FBX 7.4 size exceeded 32-bit offset limit</source>
        <translation>Binary FBX 7.4 文件大小超出 32 位偏移上限</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="331"/>
        <source>Binary FBX buffer exceeds QByteArray capacity</source>
        <translation>Binary FBX 缓冲区超出 QByteArray 容量上限</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="686"/>
        <source>Cannot write render FBX: no meshes provided</source>
        <translation>无法写出渲染 FBX：未提供网格数据</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="859"/>
        <source>Cannot write render FBX: all meshes are empty</source>
        <translation>无法写出渲染 FBX：所有网格均为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1192"/>
        <source>Render FBX output path is empty</source>
        <translation>渲染 FBX 输出路径为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1209"/>
        <source>Failed to write render mesh FBX file</source>
        <translation>写出渲染网格 FBX 文件失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1220"/>
        <source>Cannot write physics FBX: physics data is empty</source>
        <translation>无法写出物理 FBX：物理数据为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1296"/>
        <source>Cannot write physics FBX: no valid convex hulls found</source>
        <translation>无法写出物理 FBX：未找到有效凸包</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1346"/>
        <source>Physics FBX output path is empty</source>
        <translation>物理 FBX 输出路径为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1362"/>
        <source>Failed to write physics FBX file</source>
        <translation>写出物理 FBX 文件失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1374"/>
        <source>Cannot write animation FBX: skeleton has no bones</source>
        <translation>无法写出动画 FBX：骨架不包含任何骨骼</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1625"/>
        <source>Animation FBX output path is empty</source>
        <translation>动画 FBX 输出路径为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelFbxWriter.cpp" line="1642"/>
        <source>Failed to write animation FBX file</source>
        <translation>写出动画 FBX 文件失败</translation>
    </message>
</context>
<context>
    <name>ModelImportWorkflow</name>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="104"/>
        <source>Empty asset relative path.</source>
        <translation>资源相对路径为空。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="196"/>
        <source>Asset not found: %1</source>
        <translation>未找到资源：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="351"/>
        <source>Destination addon content directory is empty.</source>
        <translation>目标插件 content 目录为空。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="357"/>
        <source>CS2 base directory is required for resource compilation.</source>
        <translation>资源编译需要提供 CS2 根目录。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="377"/>
        <source>No models were requested for import.</source>
        <translation>未指定要导入的模型。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="404"/>
        <source>Loading CS2 official 86-bone character skeleton...</source>
        <translation>正在加载 CS2 官方 86 骨人物骨架...</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="416"/>
        <source>Loaded CS2 official 86-bone skeleton from %1.</source>
        <translation>已从 %1 加载 CS2 官方 86 骨骨架。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="437"/>
        <source>Parsing model (%1/%2): %3</source>
        <translation>正在解析模型（%1/%2）：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="445"/>
        <source>Skipped CS2 native model: %1</source>
        <translation>已跳过 CS2 原生模型：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="464"/>
        <source>Failed to read model &apos;%1&apos;: %2</source>
        <translation>读取模型“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="525"/>
        <source>Failed to parse model &apos;%1&apos;: %2</source>
        <translation>解析模型“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="635"/>
        <source>Character rig retargeting failed for &apos;%1&apos;: %2</source>
        <translation>模型“%1”的人物骨架重定向失败：%2</translation>
    </message>
    <message>
        <source>Retargeted character &apos;%1&apos; (%2 mapped bones, %3 constraints, %4 jiggle bones).</source>
        <translation type="vanished">已完成人物“%1”的骨架重定向（%2 根映射骨骼，%3 条约束，%4 根摇晃骨骼）。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="649"/>
        <source>Retargeted character &apos;%1&apos; (%2 mapped bones, %3 constraints, %4 jiggle bones, %5 custom animations).</source>
        <translation>已重定向人物模型“%1”（%2 根映射骨骼，%3 条约束，%4 根摇晃骨骼，%5 条自制动画）。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="677"/>
        <source>Resolving model materials and skin families...</source>
        <translation>正在解析模型材质与皮肤族...</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="799"/>
        <source>Converting %1 model material(s)...</source>
        <translation>正在转换 %1 个模型材质...</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="838"/>
        <source>Model material conversion reported failure: %1</source>
        <translation>模型材质转换失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="847"/>
        <source>Model material conversion is skipped; skipping resourcecompiler compilation for exported .vmdl files.</source>
        <translation>已跳过模型材质转换，将跳过导出 .vmdl 文件的 resourcecompiler 编译。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="885"/>
        <source>[%1] Material(s) unavailable in CS2 resources (%2); skipping resourcecompiler compilation for this model.</source>
        <translation>[%1] 材质在 CS2 资源中不可用（%2），已跳过该模型的 resourcecompiler 编译。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="910"/>
        <source>Writing FBX &amp; VMDL (%1/%2): %3</source>
        <translation>正在写出 FBX 与 VMDL（%1/%2）：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="996"/>
        <source>Invalid output path for mesh FBX: %1</source>
        <translation>网格 FBX 输出路径无效：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1013"/>
        <source>Failed to write mesh FBX &apos;%1&apos;: %2</source>
        <translation>写出网格 FBX“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1059"/>
        <source>Failed to write physics FBX &apos;%1&apos;: %2</source>
        <translation>写出物理 FBX“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1099"/>
        <source>Failed to write animation FBX &apos;%1&apos;: %2</source>
        <translation>写出动画 FBX“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1112"/>
        <source>Invalid output path for VMDL: %1</source>
        <translation>VMDL 输出路径无效：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1121"/>
        <source>Failed to write VMDL &apos;%1&apos;: %2</source>
        <translation>写出 VMDL“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1148"/>
        <source>Compiling %1 resource(s) via resourcecompiler...</source>
        <translation>正在通过 resourcecompiler 编译 %1 个资源...</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1170"/>
        <source>Resource compilation failed: %1</source>
        <translation>资源编译失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1195"/>
        <source>All %1 requested model(s) failed to import.</source>
        <translation>请求的全部 %1 个模型均导入失败。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Model/ModelImportWorkflow.cpp" line="1202"/>
        <source>Model import completed: %1 converted, %2 skipped native, %3 failed.</source>
        <translation>模型导入完成：成功转换 %1 个，跳过 CS2 原生 %2 个，失败 %3 个。</translation>
    </message>
</context>
<context>
    <name>ModelTab</name>
    <message>
        <source>Source 1 Game</source>
        <translation type="vanished">Source 1 游戏</translation>
    </message>
    <message>
        <source>Counter-Strike 2</source>
        <translation type="vanished">Counter-Strike 2</translation>
    </message>
    <message>
        <source>SELECT MDL</source>
        <translation type="vanished">选择 MDL</translation>
    </message>
    <message>
        <source>ADDON NAME:</source>
        <translation type="vanished">ADDON 名称：</translation>
    </message>
    <message>
        <source>Addon Name</source>
        <translation type="vanished">Addon 名称</translation>
    </message>
    <message>
        <source>NEW</source>
        <translation type="vanished">新建</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="108"/>
        <source>MODEL FILES</source>
        <translation>模型文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="113"/>
        <source>Import referenced models from VMF or BSP map files</source>
        <translation>从 VMF 或 BSP 地图文件导入引用的模型</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="138"/>
        <source>OPTIONS</source>
        <translation>选项</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="170"/>
        <source>Import Physics Collision</source>
        <translation>导入物理碰撞</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="172"/>
        <source>Imports convex collision hulls, mass properties, and ragdoll joint constraints from companion .phy files.</source>
        <translation>从配套的 .phy 文件导入凸包碰撞体、质量属性以及布娃娃关节约束。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="180"/>
        <source>Import Animations &amp; Flexes</source>
        <translation>导入动画与表情形态键</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="182"/>
        <source>Imports skeletal animation sequences (including .ani and $includemodel) and facial flex blend shapes.</source>
        <translation>导入骨骼动画序列（含 .ani 与 $includemodel 外部共享动画）以及面部表情形态键（BlendShape）。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="190"/>
        <source>Import All LODs</source>
        <translation>导入全部 LOD 层级</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="200"/>
        <source>High-Precision Tangents &amp; UVs</source>
        <translation>高精度切线与 UV</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="202"/>
        <source>Enables high-precision tangent frames and 32-bit texture coordinates in ModelDoc RenderMeshMarkup to reduce shading or UV quantization artifacts.</source>
        <translation>在 ModelDoc RenderMeshMarkup 中启用高精度切线空间与 32 位纹理坐标，减少法线着色或 UV 量化误差。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="210"/>
        <source>Overwrite CS2 Native Assets</source>
        <translation>覆盖 CS2 原生资源</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="212"/>
        <source>Imports and compiles selected models and materials even if Counter-Strike 2 already ships native assets at the same relative path.</source>
        <translation>即使 Counter-Strike 2 在相同相对路径已内置原生资源，仍强制导入并编译所选模型与材质。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="220"/>
        <source>Skip Model Materials</source>
        <translation>跳过模型材质</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="222"/>
        <source>Skips converting referenced .vmt materials and skips resourcecompiler compilation, exporting only the FBX files and .vmdl definition.</source>
        <translation>跳过所引用 .vmt 材质的转换并跳过 resourcecompiler 编译，仅导出 FBX 文件与 .vmdl 定义。</translation>
    </message>
    <message>
        <source>Skips converting referenced .vmt materials and exports only the model geometry, physics, and .vmdl definition.</source>
        <translation type="vanished">跳过转换引用的 .vmt 材质，仅导出模型几何体、物理碰撞和 .vmdl 定义文件。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="229"/>
        <source>Character Rig Mode:</source>
        <translation>人物骨骼模式：</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="243"/>
        <source>Off (Keep Original Skeleton)</source>
        <translation>关闭（保留原骨骼）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="244"/>
        <source>Constraint Drive (CS2 Official 86-Bone)</source>
        <translation>约束牵引（CS2 官方 86 骨）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="245"/>
        <source>Direct Rebind (CS2 Official 86-Bone)</source>
        <translation>直接重绑（CS2 官方 86 骨）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="262"/>
        <source>Constraint Drive: Injects the CS2 official 86-bone character skeleton (AnimGraph2 + NmSkeleton) and drives the original/custom bones via parent/orient constraints. Best for non-standard proportions or custom character rigs.</source>
        <translation>约束牵引：注入 CS2 官方 86 骨人物骨架（绑定 AnimGraph2 与 NmSkeleton），通过父级/朝向约束驱动原模型及自定义骨骼。最适合非标准比例或带自定义子骨的人物模型。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="265"/>
        <source>Direct Rebind: Remaps vertex skinning weights directly onto the CS2 official 86-bone skeleton and recalculates inverse bind matrices (preserving extra hair/skirt jigglebones). Best for standard-proportion CS:GO or ValveBiped characters.</source>
        <translation>直接重绑：将顶点蒙皮权重直接重映射至 CS2 官方 86 骨骨架并重算逆绑定矩阵（同时保留头发/裙摆等摇晃骨骼）。最适合标准比例的 CS:GO 或 ValveBiped 人物模型。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="267"/>
        <source>Off: Preserves the Source 1 skeleton and animations as-is. Use this for props, weapons, and non-character models.</source>
        <translation>关闭：原样保留 Source 1 骨骼与动画。适用于道具、武器及其他非人物模型。</translation>
    </message>
    <message>
        <source>Skip Animation Import (-skipcommondmxwrite)</source>
        <translation type="vanished">跳过动画导入（-skipcommondmxwrite）</translation>
    </message>
    <message>
        <source>Converts only the static 3D mesh model without extracting skeletal animations (.dmx files), significantly accelerating conversion.</source>
        <translation type="vanished">仅转换静态 3D 网格模型，不提取骨骼动画（.dmx 文件），显著加快转换速度。</translation>
    </message>
    <message>
        <source>Convert Coordinate (Y-Up to Z-Up) (-YupToZup)</source>
        <translation type="vanished">转换坐标（Y 轴向上转 Z 轴向上）（-YupToZup）</translation>
    </message>
    <message>
        <source>Transforms the model&apos;s base pose from Y-axis Up (Source 1/Maya) to Z-axis Up (Source 2 standard) to fix lying-down or rotated models.</source>
        <translation type="vanished">将模型的基础姿态从 Y 轴向上（Source 1/Maya）转换为 Z 轴向上（Source 2 标准），修复模型躺倒或旋转的问题。</translation>
    </message>
    <message>
        <source>Override &quot;lean&quot; Sequence (-overridelean)</source>
        <translation type="vanished">覆盖 lean 序列（-overridelean）</translation>
    </message>
    <message>
        <source>Overrides directional leaning animation sequences for characters or weapons with standard default poses.</source>
        <translation type="vanished">用标准默认姿态覆盖角色或武器的方向倾斜动画序列。</translation>
    </message>
    <message>
        <source>Use Studiohdr Bounds (-header_hull_bounds)</source>
        <translation type="vanished">使用 Studiohdr 边界（-header_hull_bounds）</translation>
    </message>
    <message>
        <source>Uses the bounding box dimensions defined in the MDL studio header directly, rather than calculating boundaries from collision physics hulls.</source>
        <translation type="vanished">直接使用 MDL studio 头中定义的包围盒尺寸，而不是通过碰撞物理包络计算边界。</translation>
    </message>
    <message>
        <source>Import All LODs (-lods)</source>
        <translation type="vanished">导入全部 LOD（-lods）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="192"/>
        <source>Imports all distance-based Level-of-Detail meshes (LOD 0, 1, 2...). When unchecked, only the highest detail LOD 0 is imported.</source>
        <translation>导入所有基于距离的细节层级网格（LOD 0、1、2……）。未勾选时仅导入细节最高的 LOD 0。</translation>
    </message>
    <message>
        <source>Export Weapon Anim Prefab (-write_weapon_anim_prefab)</source>
        <translation type="vanished">导出武器动画 Prefab（-write_weapon_anim_prefab）</translation>
    </message>
    <message>
        <source>Writes weapon animation sequences and bone weightlists into a reusable prefab file, prefixing each entry with the weapon filename.</source>
        <translation type="vanished">将武器动画序列和骨骼权重列表写入可复用的 prefab 文件，每个条目以武器文件名作为前缀。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="286"/>
        <source>START</source>
        <translation>开始</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ModelTab.qml" line="326"/>
        <source>STOP</source>
        <translation>停止</translation>
    </message>
</context>
<context>
    <name>ModelVmdlWriter</name>
    <message>
        <location filename="../src/Domain/Model/ModelVmdlWriter.cpp" line="1135"/>
        <source>Cannot build VMDL: ModelAsset pointer is null</source>
        <translation>无法构建 VMDL：ModelAsset 指针为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelVmdlWriter.cpp" line="1180"/>
        <source>VMDL output path is empty</source>
        <translation>VMDL 输出路径为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/ModelVmdlWriter.cpp" line="1196"/>
        <source>Failed to write modeldoc41 VMDL file</source>
        <translation>写出 modeldoc41 VMDL 文件失败</translation>
    </message>
</context>
<context>
    <name>NmoFileParser</name>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2786"/>
        <source>NMO file path is empty or invalid</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2791"/>
        <source>NMO file not found</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2808"/>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2847"/>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2869"/>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2884"/>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2905"/>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2933"/>
        <source>Unexpected end of NMO file</source>
        <translation>NMO 文件意外结束</translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2814"/>
        <source>Invalid NMO file signature</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2820"/>
        <source>Unsupported NMO file version: %1</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2830"/>
        <source>Corrupted NMO section counts</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2853"/>
        <source>Corrupted NMO objective entity count</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2875"/>
        <source>Corrupted NMO objective children count</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2911"/>
        <source>Corrupted NMO anti-objective entity count</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Bsp/Internal/BspFileReader.cpp" line="2955"/>
        <source>NMOS output path is empty or invalid</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>NormalGenerator</name>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/NormalGenerator.cpp" line="42"/>
        <source>height texture is not valid</source>
        <translation>高度纹理无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/NormalGenerator.cpp" line="47"/>
        <source>slope blur samples must be positive</source>
        <translation>坡度模糊采样数必须为正</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/NormalGenerator.cpp" line="64"/>
        <location filename="../src/Domain/Material/TextureProcess/NormalGenerator.cpp" line="104"/>
        <location filename="../src/Domain/Material/TextureProcess/NormalGenerator.cpp" line="196"/>
        <source>failed to allocate working buffers</source>
        <translation>工作缓冲区分配失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/NormalGenerator.cpp" line="189"/>
        <source>band weights must not all be zero</source>
        <translation>频段权重不能全为零</translation>
    </message>
</context>
<context>
    <name>PackArchive</name>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="247"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="348"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="478"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="494"/>
        <source>pack archive open cancelled</source>
        <translation>打开打包归档已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="483"/>
        <source>pack archive path is empty or invalid</source>
        <translation>打包归档路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="488"/>
        <source>pack archive file not found</source>
        <translation>未找到打包归档文件</translation>
    </message>
    <message>
        <source>file is not a supported pack archive or failed to parse</source>
        <translation type="vanished">文件不是受支持的打包归档，或解析失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="254"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="262"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="270"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="277"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="287"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="294"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="302"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="311"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="319"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="355"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="369"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="383"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="393"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="404"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="411"/>
        <source>failed to open pack archive</source>
        <translation>打开打包归档失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="555"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="583"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="618"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="660"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="758"/>
        <source>pack archive is not open</source>
        <translation>打包归档未打开</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="578"/>
        <source>check pack entry cancelled</source>
        <translation>检查打包条目已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="588"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="623"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="670"/>
        <source>entry path is empty</source>
        <translation>条目路径为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="595"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="630"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="677"/>
        <source>entry path is invalid or traverses outside directory</source>
        <translation>条目路径无效或越界逃逸出目录</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="167"/>
        <source>entry not found in pack archive</source>
        <translation>在打包归档中未找到该条目</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="195"/>
        <source>failed to open pack archive volume</source>
        <translation>打开打包归档分卷失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="205"/>
        <source>pack entry range exceeds archive bounds</source>
        <translation>打包条目范围超出归档边界</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="212"/>
        <source>failed to seek pack archive entry</source>
        <translation>定位打包归档条目失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="228"/>
        <source>failed to read pack archive entry</source>
        <translation>读取打包归档条目失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="655"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="686"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="728"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="753"/>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="774"/>
        <source>pack extraction cancelled</source>
        <translation>提取打包归档已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="665"/>
        <source>destination file path is empty or invalid</source>
        <translation>目标文件路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="697"/>
        <source>failed to create destination directory</source>
        <translation>创建目标目录失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="705"/>
        <source>failed to open destination file for writing</source>
        <translation>无法打开目标文件进行写入</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="714"/>
        <source>destination file escapes base directory via reparse point</source>
        <translation>目标文件通过重解析点逃逸出基目录</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="738"/>
        <source>failed to extract entry to destination file</source>
        <translation>提取条目到目标文件失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="763"/>
        <source>destination directory path is empty or invalid</source>
        <translation>目标目录路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchive.cpp" line="780"/>
        <source>archive entry traverses outside destination directory</source>
        <translation>归档条目越界逃逸出目标目录</translation>
    </message>
    <message>
        <source>failed to extract one or more entries</source>
        <translation type="vanished">提取一个或多个条目失败</translation>
    </message>
</context>
<context>
    <name>PackArchivePool</name>
    <message>
        <location filename="../src/Domain/Package/PackArchivePool.cpp" line="32"/>
        <location filename="../src/Domain/Package/PackArchivePool.cpp" line="46"/>
        <location filename="../src/Domain/Package/PackArchivePool.cpp" line="116"/>
        <location filename="../src/Domain/Package/PackArchivePool.cpp" line="123"/>
        <source>archive open cancelled</source>
        <translation>打开归档已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/PackArchivePool.cpp" line="38"/>
        <source>pack archive path is empty or invalid</source>
        <translation>打包归档路径为空或无效</translation>
    </message>
</context>
<context>
    <name>ParticleImportService</name>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="286"/>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="429"/>
        <source>ParticleImportService instance must be managed by std::shared_ptr to start async operations</source>
        <translation>ParticleImportService 实例必须由 std::shared_ptr 管理才能启动异步操作</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="298"/>
        <source>Another import operation is already in progress</source>
        <translation>已有导入操作正在进行</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="379"/>
        <source>Failed to start async import task: %1</source>
        <translation>启动异步导入任务失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="388"/>
        <source>Failed to start async import task due to an unknown exception</source>
        <translation>因未知异常导致启动异步导入任务失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="323"/>
        <source>Import Particle: %1</source>
        <translation>导入粒子：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="326"/>
        <source>Import Particles (%1 files)</source>
        <translation>导入粒子（%1 个文件）</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="191"/>
        <source>Source PCF file does not exist: %1</source>
        <translation>源 PCF 文件不存在：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="156"/>
        <source>Prerequisite service is unavailable</source>
        <translation type="unfinished">前置准备服务不可用</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="202"/>
        <source>No valid source PCF files specified</source>
        <translation>未指定有效的源 PCF 文件</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="205"/>
        <source>Starting particle import for addon &apos;%1&apos; with %2 PCF file(s)</source>
        <translation>开始为附加内容 &apos;%1&apos; 导入粒子（%2 个 PCF 文件）</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="228"/>
        <source>Successfully compiled %1 particle resource(s).</source>
        <translation>成功编译 %1 个粒子资源。</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="231"/>
        <source>%1 particle resource(s) succeeded, %2 failed.</source>
        <translation>%1 个粒子资源成功，%2 个失败。</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="240"/>
        <source>Particle import failed: No particle resources could be compiled.</source>
        <translation>粒子导入失败：无法编译任何粒子资源。</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="439"/>
        <source>Another map particle scan is already in progress</source>
        <translation>已有另一个地图粒子扫描任务正在进行中</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="471"/>
        <source>No BSP map files were specified</source>
        <translation>未指定 BSP 地图文件</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="486"/>
        <source>Map particle scan was cancelled</source>
        <translation>地图粒子扫描已取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="496"/>
        <source>Failed to scan BSP &apos;%1&apos;: %2</source>
        <translation>扫描 BSP“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="534"/>
        <source>Failed to scan selected BSP map files</source>
        <translation>扫描所选 BSP 地图文件失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="583"/>
        <source>Failed to start map particle scan: %1</source>
        <translation>启动地图粒子扫描失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="591"/>
        <source>Failed to start map particle scan due to an unknown exception</source>
        <translation>由于未知异常，启动地图粒子扫描失败</translation>
    </message>
    <message>
        <source>Source PCF path cannot be empty</source>
        <translation type="vanished">源 PCF 路径不能为空</translation>
    </message>
    <message>
        <source>Source PCF file does not exist</source>
        <translation type="vanished">源 PCF 文件不存在</translation>
    </message>
    <message>
        <source>Starting particle import for addon &apos;%1&apos; with PCF &apos;%2&apos;</source>
        <translation type="vanished">开始为附加内容 &apos;%1&apos; 导入粒子（PCF：&apos;%2&apos;）</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="213"/>
        <source>Particle import workflow was cancelled</source>
        <translation>粒子导入工作流已取消</translation>
    </message>
    <message>
        <source>Particle import workflow failed: %1</source>
        <translation type="vanished">粒子导入工作流失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="218"/>
        <source>Particle import workflow was skipped: %1</source>
        <translation>粒子导入工作流已跳过：%1</translation>
    </message>
    <message>
        <source>Particle import workflow finished successfully: %1 converted, %2 compiled</source>
        <translation type="vanished">粒子导入工作流成功完成：%1 个已转换，%2 个已编译</translation>
    </message>
    <message>
        <location filename="../src/Application/Particle/ParticleImportService.cpp" line="632"/>
        <source>Particle import failed</source>
        <translation>粒子导入失败</translation>
    </message>
</context>
<context>
    <name>ParticleImportWorkflow</name>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="339"/>
        <source>Empty asset relative path.</source>
        <translation>资源相对路径为空。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="402"/>
        <source>Asset not found: %1</source>
        <translation>未找到资源：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="769"/>
        <source>Skipping cleanup of artifact outside expected base directory: %1</source>
        <translation>跳过清理超出预期基目录的产物：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="780"/>
        <source>Failed to clean up generated artifact: %1 (%2)</source>
        <translation>清理生成的产物失败：%1（%2）</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="807"/>
        <source>Cleaned up %1 half-finished artifact(s) after cancelled/failed import</source>
        <translation>在导入取消/失败后清理了 %1 个未完成的产物</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="833"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="906"/>
        <source>No source PCF files specified</source>
        <translation>未指定源 PCF 文件</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="840"/>
        <source>CS2 base directory and addon name are required</source>
        <translation>需要指定 CS2 根目录和插件（Addon）名称</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="920"/>
        <source>Parsing PCF (%1/%2): %3</source>
        <translation>正在解析 PCF（%1/%2）：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="940"/>
        <source>Failed to read PCF asset &apos;%1&apos;: %2</source>
        <translation>读取 PCF 资产“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="951"/>
        <source>Failed to read PCF file: %1</source>
        <translation>读取 PCF 文件失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="962"/>
        <source>Failed to parse PCF &apos;%1&apos;: %2</source>
        <translation>解析 PCF“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="980"/>
        <source>PCF &apos;%1&apos; contains no particle systems</source>
        <translation>PCF“%1”不包含任何粒子系统</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1009"/>
        <source>No particle systems could be parsed from the selected PCF files</source>
        <translation>未能从所选 PCF 文件中解析出任何粒子系统</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1014"/>
        <source>Resolving cross-PCF particle dependencies...</source>
        <translation>正在解析跨 PCF 粒子依赖...</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1052"/>
        <source>Cross-PCF dependency depth limit (%1) reached for particle system &apos;%2&apos;</source>
        <translation>粒子系统“%2”已达到跨 PCF 依赖深度上限（%1）</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1089"/>
        <source>Referenced particle system &apos;%1&apos; was not found in batch, CS2 native assets, or Source 1 PCFs</source>
        <translation>在当前批次、CS2 原生资产或 Source 1 PCF 中均未找到所引用的粒子系统“%1”</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1151"/>
        <source>Empty target .vtex path</source>
        <translation>目标 .vtex 路径为空</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1218"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1361"/>
        <source>Invalid texture output path: %1</source>
        <translation>无效的贴图输出路径：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1250"/>
        <source>Invalid sheet output path: %1</source>
        <translation>无效的精灵图集输出路径：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1310"/>
        <source>Invalid frame output path: %1</source>
        <translation>无效的动画帧输出路径：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1333"/>
        <source>Invalid MKS output path: %1</source>
        <translation>无效的 MKS 输出路径：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1391"/>
        <source>Invalid .vtex output path: %1</source>
        <translation>无效的 .vtex 输出路径：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1424"/>
        <source>Resolving particle material (%1/%2): %3</source>
        <translation>正在解析粒子材质（%1/%2）：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1469"/>
        <source>Failed to export normal map &apos;%1&apos; for material &apos;%2&apos;: %3</source>
        <translation>为材质“%2”导出法线贴图“%1”失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1517"/>
        <source>Failed to export Subrect texture &apos;%1&apos; for material &apos;%2&apos;: %3</source>
        <translation>为材质“%2”导出 Subrect 贴图“%1”失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1536"/>
        <source>Failed to export base texture &apos;%1&apos; for material &apos;%2&apos;: %3</source>
        <translation>为材质“%2”导出基础贴图“%1”失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1555"/>
        <source>Failed to export secondary texture &apos;%1&apos; for material &apos;%2&apos;: %3</source>
        <translation>为材质“%2”导出次级贴图“%1”失败：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1565"/>
        <source>Failed to parse VMT &apos;%1&apos;: %2</source>
        <translation>解析 VMT“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1579"/>
        <source>Particle material VMT not found: %1</source>
        <translation>未找到粒子材质 VMT：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1630"/>
        <source>Importing %1 particle model dependency(ies)...</source>
        <translation>正在导入 %1 个粒子依赖模型...</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1684"/>
        <source>Particle model import warning: %1</source>
        <translation>粒子模型导入警告：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1710"/>
        <source>Translating particle system (%1/%2): %3</source>
        <translation>正在转换粒子系统（%1/%2）：%3</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1724"/>
        <source>Failed to translate particle system &apos;%1&apos;: %2</source>
        <translation>转换粒子系统“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1742"/>
        <source>Invalid output path for VPCF: %1</source>
        <translation>无效的 VPCF 输出路径：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1752"/>
        <source>Failed to write VPCF &apos;%1&apos;: %2</source>
        <translation>写入 VPCF“%1”失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1786"/>
        <source>Compiling %1 generated resource(s)</source>
        <translation>正在编译 %1 个生成的资源</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1843"/>
        <source>Particle system failed to compile: %1</source>
        <translation>粒子系统编译失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="827"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="913"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="937"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1039"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1069"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1414"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1443"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1466"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1488"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1514"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1533"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1552"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1626"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1656"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1705"/>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1812"/>
        <source>Particle import was cancelled</source>
        <translation>粒子导入已取消</translation>
    </message>
    <message>
        <source>Failed to create Source 1 particles directory: %1</source>
        <translation type="vanished">创建 Source 1 粒子目录失败：%1</translation>
    </message>
    <message>
        <source>Failed to copy PCF file to Source 1 particles folder: %1</source>
        <translation type="vanished">复制 PCF 文件至 Source 1 粒子文件夹失败：%1</translation>
    </message>
    <message>
        <source>Staged PCF file to Source 1 particles folder: %1</source>
        <translation type="vanished">已暂存 PCF 文件至 Source 1 粒子文件夹：%1</translation>
    </message>
    <message>
        <source>Converting PCF (%1/%2): %3</source>
        <translation type="vanished">正在转换 PCF（%1/%2）：%3</translation>
    </message>
    <message>
        <source>Converting PCF with source1import: %1</source>
        <translation type="vanished">正在使用 source1import 转换 PCF：%1</translation>
    </message>
    <message>
        <source>No .vpcf files generated from PCF: %1</source>
        <translation type="vanished">未从 PCF 生成任何 .vpcf 文件：%1</translation>
    </message>
    <message>
        <source>PCF &apos;%1&apos;: %2 .vpcf generated, %3 failed</source>
        <translation type="vanished">PCF &apos;%1&apos;：生成了 %2 个 .vpcf，%3 个失败</translation>
    </message>
    <message>
        <source>PCF &apos;%1&apos;: %2 .vpcf generated</source>
        <translation type="vanished">PCF &apos;%1&apos;：生成了 %2 个 .vpcf</translation>
    </message>
    <message>
        <source>PCF conversion failed for &apos;%1&apos;: %2</source>
        <translation type="vanished">PCF &apos;%1&apos; 转换失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1774"/>
        <source>No .vpcf files were generated from the selected PCF files</source>
        <translation>未能从所选 PCF 文件中生成任何 .vpcf 文件</translation>
    </message>
    <message>
        <source>Compiling %1 generated .vpcf resource(s)</source>
        <translation type="vanished">正在编译 %1 个生成的 .vpcf 资源</translation>
    </message>
    <message>
        <source>Copied PCF file to Source 1 particles folder: %1</source>
        <translation type="vanished">已复制 PCF 文件至 Source 1 粒子文件夹：%1</translation>
    </message>
    <message>
        <source>PCF file is already inside Source 1 particles folder: %1</source>
        <translation type="vanished">PCF 文件已位于 Source 1 粒子文件夹内：%1</translation>
    </message>
    <message>
        <source>Converting PCF with source1import</source>
        <translation type="vanished">使用 source1import 转换 PCF</translation>
    </message>
    <message>
        <source>PCF conversion failed: %1</source>
        <translation type="vanished">PCF 转换失败：%1</translation>
    </message>
    <message>
        <source>No .vpcf files generated from PCF conversion</source>
        <translation type="vanished">PCF 转换未生成 .vpcf 文件</translation>
    </message>
    <message>
        <source>Compiling generated .vpcf resources</source>
        <translation type="vanished">编译生成的 .vpcf 资源</translation>
    </message>
    <message>
        <source>Resource compilation failed: %1</source>
        <translation type="vanished">资源编译失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1854"/>
        <source>No particle resources were successfully compiled</source>
        <translation>未能成功编译任何粒子资源</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1869"/>
        <source>Native particle import summary: %1 compiled, %2 failed, %3 cascaded, %4 texture(s) exported (%5 CS2 native reused), %6 model(s) converted (%7 CS2 native reused).</source>
        <translation>原生粒子导入汇总：成功编译 %1 个，失败 %2 个，级联导出 %3 个，导出贴图 %4 张（复用 CS2 原生 %5 张），转换模型 %6 个（复用 CS2 原生 %7 个）。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Particle/ParticleImportWorkflow.cpp" line="1882"/>
        <source>Particle import and compilation completed successfully</source>
        <translation>粒子导入与编译成功完成</translation>
    </message>
</context>
<context>
    <name>ParticleTab</name>
    <message>
        <source>Source 1 Game</source>
        <translation type="vanished">Source 1 游戏</translation>
    </message>
    <message>
        <source>Counter-Strike 2</source>
        <translation type="vanished">Counter-Strike 2</translation>
    </message>
    <message>
        <source>SELECT PCF</source>
        <translation type="vanished">选择 PCF</translation>
    </message>
    <message>
        <source>ADDON NAME:</source>
        <translation type="vanished">ADDON 名称：</translation>
    </message>
    <message>
        <source>Addon Name</source>
        <translation type="vanished">Addon 名称</translation>
    </message>
    <message>
        <source>NEW</source>
        <translation type="vanished">新建</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="107"/>
        <source>PARTICLE FILES</source>
        <translation>粒子文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="112"/>
        <source>Import referenced particles from BSP map files</source>
        <translation>从 BSP 地图文件导入引用的粒子</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="136"/>
        <source>OPTIONS</source>
        <translation>选项</translation>
    </message>
    <message>
        <source>Allow Depth Blend (-particle_allow_depth_blend)</source>
        <translation type="vanished">允许深度混合（-particle_allow_depth_blend）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="170"/>
        <source>Respects $DEPTHBLEND in particle materials to smoothly feather and blend smoke, fire, and fog edges with surrounding world geometry.</source>
        <translation>遵循粒子材质中的 $DEPTHBLEND，使烟雾、火焰和雾的边缘与周围世界几何体平滑羽化融合。</translation>
    </message>
    <message>
        <source>Disable Diffuse Lighting (-particle_disable_diffuse)</source>
        <translation type="vanished">禁用漫反射光照（-particle_disable_diffuse）</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="168"/>
        <source>Allow Depth Blend</source>
        <translation>允许深度混合</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="178"/>
        <source>Disable Diffuse Lighting</source>
        <translation>禁用漫反射光照</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="180"/>
        <source>Prevents scene lighting from tinting or darkening particle sprites, preserving their intended self-luminous or vivid colors.</source>
        <translation>防止场景光照对粒子精灵染色或变暗，保留其自发光或鲜艳的原有色彩。</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="199"/>
        <source>START</source>
        <translation>开始</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/tabs/ParticleTab.qml" line="234"/>
        <source>STOP</source>
        <translation>停止</translation>
    </message>
</context>
<context>
    <name>ParticleTranslator</name>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="648"/>
        <source>[%1] Stripped legacy VisibilityInputs (m_nCPin=%2, proxyRadius=%3) on trail/rope renderer to prevent bv=12 occlusion invisibility.</source>
        <translation>[%1] 已清理拖尾/绳索渲染器上的遗留 VisibilityInputs（m_nCPin=%2，proxyRadius=%3），以防止 bv=12 下遮挡隐身。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="699"/>
        <source>[%1] Material &apos;%2&apos; has $splinetype=%3 on sprite renderer; kept renderer enabled (warn only).</source>
        <translation>[%1] 精灵渲染器使用的材质“%2”设置了 $splinetype=%3；已保持渲染器启用（仅警告）。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="706"/>
        <source>[%1] Material &apos;%2&apos; has $splinetype=0 on trail/rope renderer; kept renderer enabled (warn only).</source>
        <translation>[%1] 拖尾/绳索渲染器使用的材质“%2”设置了 $splinetype=0；已保持渲染器启用（仅警告）。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="916"/>
        <source>[%1] Material &apos;%2&apos; was not resolved to a .vtex path; renderer emitted without texture binding.</source>
        <translation>[%1] 材质“%2”未能解析为 .vtex 路径；渲染器已输出但未绑定贴图。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1015"/>
        <source>[%1] Position Within Sphere Random requested multi-CP distribution; normalized to PT_TYPE_CONTROL_POINT (CP%2) for bv=12.</source>
        <translation>[%1] Position Within Sphere Random 请求了多控制点分布；已针对 bv=12 规范化为 PT_TYPE_CONTROL_POINT（CP%2）。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1109"/>
        <source>[%1] Model particle references &apos;%2&apos; which was not found in CS2 native assets or converted models.</source>
        <translation>[%1] 模型粒子引用的“%2”在 CS2 原生资产或已转换模型中均未找到。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1125"/>
        <source>[%1] Upgraded obsolete renderer &apos;render_lights&apos; to C_OP_RenderStandardLight.</source>
        <translation>[%1] 已将废弃渲染器“render_lights”升级为 C_OP_RenderStandardLight。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1142"/>
        <source>[%1] Replaced obsolete renderer &apos;render_screen_velocity_rotate&apos; with C_OP_RenderSprites + C_OP_Orient2DRelToCP.</source>
        <translation>[%1] 已将废弃渲染器“render_screen_velocity_rotate”替换为 C_OP_RenderSprites + C_OP_Orient2DRelToCP。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1154"/>
        <source>[%1] Downgraded obsolete renderer &apos;render_points&apos; to small-radius C_OP_RenderSprites.</source>
        <translation>[%1] 已将废弃渲染器“render_points”降级为小半径 C_OP_RenderSprites。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1166"/>
        <source>[%1] Omitted deprecated &apos;scale emission to used control points&apos; (m_flEmissionScale) on C_OP_ContinuousEmitter for bv=12.</source>
        <translation>[%1] 已针对 bv=12 忽略 C_OP_ContinuousEmitter 上废弃的“scale emission to used control points”（m_flEmissionScale）。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1194"/>
        <source>[%1] Omitted deprecated &apos;scale emission to used control points&apos; (m_flEmissionScale) on C_OP_NoiseEmitter for bv=12.</source>
        <translation>[%1] 已针对 bv=12 忽略 C_OP_NoiseEmitter 上废弃的“scale emission to used control points”（m_flEmissionScale）。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1311"/>
        <source>[%1] C_OP_TwistAroundAxis references CP%2 with no in-system CP writer (in bv&gt;=3 it rotates around CP%2 instead of CP0).</source>
        <translation>[%1] C_OP_TwistAroundAxis 引用了系统内未写入的 CP%2（在 bv&gt;=3 中将围绕 CP%2 而非 CP0 旋转）。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1445"/>
        <source>[%1] Unresolved %2 particle system reference &apos;%3&apos;.</source>
        <translation>[%1] 未解析的 %2 粒子系统引用“%3”。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1556"/>
        <source>Particle system definition is null.</source>
        <translation>粒子系统定义为空。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1609"/>
        <source>[%1] Skipped unmapped Source 1 operator &apos;%2&apos;.</source>
        <translation>[%1] 已跳过未映射的 Source 1 算子“%2”。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1640"/>
        <source>[%1] Skipped unmapped Source 1 initializer &apos;%2&apos;.</source>
        <translation>[%1] 已跳过未映射的 Source 1 初始化器“%2”。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1651"/>
        <source>[%1] Eliminated shadowed single-write initializer &apos;%2&apos; (attribute mask 0x%3 already initialized) for bv=12 equivalence.</source>
        <translation>[%1] 已针对 bv=12 语义等价剔除被覆盖的单写初始化器“%2”（属性掩码 0x%3 已被前置初始化）。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Particle/ParticleTranslator.cpp" line="1716"/>
        <source>[%1] Unresolved child particle system &apos;%2&apos;; omitted from m_Children.</source>
        <translation>[%1] 未解析的子粒子系统“%2”；已从 m_Children 中省略。</translation>
    </message>
</context>
<context>
    <name>PcfParser</name>
    <message>
        <location filename="../src/Domain/Particle/PcfParser.cpp" line="325"/>
        <source>DMX document format is &apos;%1&apos;, expected &apos;pcf&apos;</source>
        <translation>DMX 文档格式为“%1”，预期为“pcf”</translation>
    </message>
</context>
<context>
    <name>ProcessRunner</name>
    <message>
        <location filename="../src/Core/Process/ProcessRunner.cpp" line="31"/>
        <source>Executable path is empty.</source>
        <translation>可执行文件路径为空。</translation>
    </message>
    <message>
        <location filename="../src/Core/Process/ProcessRunner.cpp" line="65"/>
        <source>Process startup timed out.</source>
        <translation>进程启动超时。</translation>
    </message>
    <message>
        <location filename="../src/Core/Process/ProcessRunner.cpp" line="121"/>
        <location filename="../src/Core/Process/ProcessRunner.cpp" line="163"/>
        <source>Process was cancelled by user.</source>
        <translation>进程已被用户取消。</translation>
    </message>
</context>
<context>
    <name>ResourceCompilerTool</name>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="261"/>
        <source>Resource compiler path is invalid</source>
        <translation>资源编译器路径无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="266"/>
        <source>Resource compiler does not exist</source>
        <translation>资源编译器不存在</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="271"/>
        <source>CS2 game directory cannot be empty</source>
        <translation>CS2 游戏目录不能为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="276"/>
        <source>Resource list to compile cannot be empty</source>
        <translation>待编译资源列表不能为空</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="113"/>
        <source>resourcecompiler cancelled</source>
        <translation>resourcecompiler 已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="116"/>
        <source>resourcecompiler was cancelled</source>
        <translation>resourcecompiler 已被取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="61"/>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="119"/>
        <source>Resource compiler was cancelled</source>
        <translation>资源编译器已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="32"/>
        <source>Failed to open temporary filelist: %1</source>
        <translation>打开临时文件列表失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="38"/>
        <source>Security boundary violation: Temporary filelist escaped system temp directory</source>
        <translation>安全边界违规：临时文件清单逃逸出系统临时目录</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="128"/>
        <source>resourcecompiler crashed: %1</source>
        <translation>resourcecompiler 崩溃：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="131"/>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="144"/>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="157"/>
        <source>resourcecompiler.exe</source>
        <translation>resourcecompiler.exe</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="132"/>
        <source>Resource compiler crashed</source>
        <translation>资源编译器崩溃</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="137"/>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="138"/>
        <source>Timed out</source>
        <translation>已超时</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="141"/>
        <source>resourcecompiler timed out after %1 ms</source>
        <translation>resourcecompiler 在 %1 毫秒后超时</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="145"/>
        <source>Resource compiler timed out</source>
        <translation>资源编译器执行超时</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="154"/>
        <source>resourcecompiler failed to start: %1</source>
        <translation>resourcecompiler 启动失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="158"/>
        <source>Failed to start resource compiler</source>
        <translation>资源编译器启动失败</translation>
    </message>
    <message>
        <source>Compiled VPCF_C: %1</source>
        <translation type="vanished">已编译 VPCF_C：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="194"/>
        <source>resourcecompiler returned failure with exit code %1</source>
        <translation>resourcecompiler 返回失败，退出码 %1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="195"/>
        <source>; </source>
        <translation>; </translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="201"/>
        <source>resourcecompiler failed: %1</source>
        <translation>resourcecompiler 失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="205"/>
        <source>Resource compilation failed</source>
        <translation>资源编译失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="210"/>
        <source>Compiled %1 asset(s)</source>
        <translation>已编译 %1 个资源</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ResourceCompilerTool.cpp" line="220"/>
        <source>Successfully compiled %1 resource(s)</source>
        <translation>成功编译 %1 个资源</translation>
    </message>
    <message>
        <source>No particle resources were successfully compiled</source>
        <translation type="vanished">未能成功编译任何粒子资源</translation>
    </message>
</context>
<context>
    <name>Result</name>
    <message>
        <location filename="../src/Core/Result/Result.h" line="110"/>
        <location filename="../src/Core/Result/Result.h" line="219"/>
        <source>Operation cancelled</source>
        <translation>操作已取消</translation>
    </message>
    <message>
        <location filename="../src/Core/Result/Result.h" line="123"/>
        <location filename="../src/Core/Result/Result.h" line="231"/>
        <source>Operation skipped</source>
        <translation>操作已跳过</translation>
    </message>
</context>
<context>
    <name>Sha256</name>
    <message>
        <location filename="../src/Core/Hash/Sha256.cpp" line="14"/>
        <location filename="../src/Core/Hash/Sha256.cpp" line="47"/>
        <source>SHA-256 calculation cancelled</source>
        <translation>SHA-256 计算已取消</translation>
    </message>
    <message>
        <location filename="../src/Core/Hash/Sha256.cpp" line="20"/>
        <source>File path is empty or invalid</source>
        <translation>文件路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Core/Hash/Sha256.cpp" line="28"/>
        <source>File not found</source>
        <translation>未找到文件</translation>
    </message>
    <message>
        <location filename="../src/Core/Hash/Sha256.cpp" line="35"/>
        <source>Failed to open file for reading: %1</source>
        <translation>无法打开文件进行读取：%1</translation>
    </message>
    <message>
        <location filename="../src/Core/Hash/Sha256.cpp" line="53"/>
        <source>Failed to read file: %1</source>
        <translation>读取文件失败：%1</translation>
    </message>
</context>
<context>
    <name>SkyboxCubeBuilder</name>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="246"/>
        <source>no skybox faces provided</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="263"/>
        <source>skybox face image must be square</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="273"/>
        <source>face resolution cannot be negative</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="55"/>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="290"/>
        <source>face resolution exceeds maximum supported size (8192)</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="46"/>
        <source>skybox face image is invalid</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="62"/>
        <source>failed to allocate skybox face buffer</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="146"/>
        <source>skybox face image is null or empty</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="157"/>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="312"/>
        <source>failed to normalize skybox face image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="349"/>
        <source>failed to allocate cube canvas</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="372"/>
        <source>directory path is invalid</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="377"/>
        <source>directory does not exist</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="384"/>
        <source>directory permission denied</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="390"/>
        <source>skybox base name cannot be empty</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="454"/>
        <source>failed to read skybox face texture</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/SkyboxCubeBuilder.cpp" line="461"/>
        <source>no skybox face textures found for base name</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>SmoothnessGenerator</name>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/SmoothnessGenerator.cpp" line="71"/>
        <source>smoothness generation requires a valid color image (3-4 channels)</source>
        <translation>光滑度生成需要有效的颜色图像（3-4 通道）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/SmoothnessGenerator.cpp" line="77"/>
        <source>metallic texture is not valid</source>
        <translation>金属度纹理无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/SmoothnessGenerator.cpp" line="84"/>
        <source>metallic texture size must match the diffuse texture</source>
        <translation>金属度纹理尺寸必须与漫反射纹理一致</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/SmoothnessGenerator.cpp" line="121"/>
        <source>failed to allocate working buffers</source>
        <translation>工作缓冲区分配失败</translation>
    </message>
</context>
<context>
    <name>SoundEventKv3Writer</name>
    <message>
        <location filename="../src/Domain/Audio/SoundEventKv3Writer.cpp" line="212"/>
        <source>Failed to write KV3 soundevents file</source>
        <translation>写入 KV3 soundevents 文件失败</translation>
    </message>
    <message>
        <source>Unknown error writing KV3 soundevents file</source>
        <translation type="vanished">写入 KV3 soundevents 文件时发生未知错误</translation>
    </message>
</context>
<context>
    <name>SoundscapeConvertService</name>
    <message>
        <source>soundscape_</source>
        <translation type="vanished">soundscape_</translation>
    </message>
    <message>
        <source>Failed to parse soundscape content: %1</source>
        <translation type="vanished">解析 soundscape 内容失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Soundscape/SoundscapeConvertService.cpp" line="81"/>
        <source>Failed to convert soundscape content: %1</source>
        <translation>转换 soundscape 内容失败：%1</translation>
    </message>
    <message>
        <source>Source soundscape file does not exist</source>
        <translation type="vanished">源 soundscape 文件不存在</translation>
    </message>
    <message>
        <source>Security boundary violation: Target soundevents file &apos;%1&apos; is not within expected base directory &apos;%2&apos;</source>
        <translation type="vanished">安全边界违规：目标 soundevents 文件“%1”不在预期的基目录“%2”内</translation>
    </message>
    <message>
        <source>Failed to parse soundscape file: %1</source>
        <translation type="vanished">解析 soundscape 文件失败：%1</translation>
    </message>
    <message>
        <source>Failed to write target .vsndevts file: %1</source>
        <translation type="vanished">写入目标 .vsndevts 文件失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Application/Soundscape/SoundscapeConvertService.cpp" line="93"/>
        <source>Failed to convert soundscape file: %1</source>
        <translation>转换 soundscape 文件失败：%1</translation>
    </message>
    <message>
        <source>Starting soundscape conversion for map &apos;%1&apos;</source>
        <translation type="vanished">开始为地图 &apos;%1&apos; 转换 soundscape</translation>
    </message>
    <message>
        <source>Scripts directory not found: %1</source>
        <translation type="vanished">未找到脚本目录：%1</translation>
    </message>
    <message>
        <source>No scripts directory found to convert</source>
        <translation type="vanished">未找到可转换的脚本目录</translation>
    </message>
    <message>
        <source>soundscapes.txt</source>
        <translation type="vanished">soundscapes.txt</translation>
    </message>
    <message>
        <source>soundscapes.vsc</source>
        <translation type="vanished">soundscapes.vsc</translation>
    </message>
    <message>
        <source>No soundscape files found to convert for map &apos;%1&apos;</source>
        <translation type="vanished">地图 &apos;%1&apos; 没有可转换的 soundscape 文件</translation>
    </message>
    <message>
        <source>No soundscape files found</source>
        <translation type="vanished">未找到 soundscape 文件</translation>
    </message>
    <message>
        <source>soundevents</source>
        <translation type="vanished">soundevents</translation>
    </message>
    <message>
        <source>Soundscape conversion cancelled by user</source>
        <translation type="vanished">soundscape 转换已被用户取消</translation>
    </message>
    <message>
        <source>Target file path &apos;%1&apos; traverses outside destination directory</source>
        <translation type="vanished">目标文件路径“%1”越界逃逸出目标目录</translation>
    </message>
    <message>
        <source>Target file path traverses outside destination directory</source>
        <translation type="vanished">目标文件路径越界逃逸出目标目录</translation>
    </message>
    <message>
        <source>Failed to convert %1: %2</source>
        <translation type="vanished">转换 %1 失败：%2</translation>
    </message>
    <message>
        <source>Soundscape conversion completed: %1 soundscapes converted, %2 soundevents generated, %3 files written, %4 unique raw sound assets referenced.</source>
        <translation type="vanished">soundscape 转换完成：转换了 %1 个 soundscape，生成了 %2 个 soundevent，写入了 %3 个文件，引用了 %4 个唯一的原始声音资源。</translation>
    </message>
    <message>
        <source>Soundscape conversion completed successfully</source>
        <translation type="vanished">soundscape 转换成功完成</translation>
    </message>
    <message>
        <location filename="../src/Application/Soundscape/SoundscapeConvertService.cpp" line="104"/>
        <source>Soundscape conversion failed for map &apos;%1&apos;</source>
        <translation>地图 &apos;%1&apos; 的 soundscape 转换失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Soundscape/SoundscapeConvertService.cpp" line="113"/>
        <source>All</source>
        <translation>全部</translation>
    </message>
    <message>
        <location filename="../src/Application/Soundscape/SoundscapeConvertService.cpp" line="115"/>
        <source>Convert Soundscapes: %1</source>
        <translation>转换 Soundscape：%1</translation>
    </message>
</context>
<context>
    <name>SoundscapeConvertWorkflow</name>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="52"/>
        <source>Failed to parse soundscape content: %1</source>
        <translation type="unfinished">解析 soundscape 内容失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="87"/>
        <source>Source soundscape file does not exist</source>
        <translation type="unfinished">源 soundscape 文件不存在</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="95"/>
        <source>Failed to parse soundscape file: %1</source>
        <translation type="unfinished">解析 soundscape 文件失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="105"/>
        <source>Failed to write target .vsndevts file: %1</source>
        <translation type="unfinished">写入目标 .vsndevts 文件失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="135"/>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="207"/>
        <source>Soundscape conversion cancelled by user</source>
        <translation type="unfinished">soundscape 转换已被用户取消</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="139"/>
        <source>Starting soundscape conversion for map &apos;%1&apos;</source>
        <translation type="unfinished">开始为地图 &apos;%1&apos; 转换 soundscape</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="147"/>
        <source>Scripts directory not found: %1</source>
        <translation type="unfinished">未找到脚本目录：%1</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="149"/>
        <source>No scripts directory found to convert</source>
        <translation type="unfinished">未找到可转换的脚本目录</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="172"/>
        <source>No soundscape files found to convert for map &apos;%1&apos;</source>
        <translation type="unfinished">地图 &apos;%1&apos; 没有可转换的 soundscape 文件</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="174"/>
        <source>No soundscape files found</source>
        <translation type="unfinished">未找到 soundscape 文件</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="216"/>
        <source>Target file path &apos;%1&apos; traverses outside destination directory</source>
        <translation type="unfinished">目标文件路径“%1”越界逃逸出目标目录</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="220"/>
        <source>Target file path traverses outside destination directory</source>
        <translation type="unfinished">目标文件路径越界逃逸出目标目录</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="225"/>
        <source>Converting %1 -&gt; %2</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="229"/>
        <source>Failed to convert %1: %2</source>
        <translation type="unfinished">转换 %1 失败：%2</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="254"/>
        <source>Soundscape conversion completed: %1 soundscapes converted, %2 soundevents generated, %3 files written, %4 unique raw sound assets referenced.</source>
        <translation type="unfinished">soundscape 转换完成：转换了 %1 个 soundscape，生成了 %2 个 soundevent，写入了 %3 个文件，引用了 %4 个唯一的原始声音资源。</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Soundscape/SoundscapeConvertWorkflow.cpp" line="262"/>
        <source>Soundscape conversion completed successfully</source>
        <translation type="unfinished">soundscape 转换成功完成</translation>
    </message>
</context>
<context>
    <name>SoundscapeParser</name>
    <message>
        <location filename="../src/Domain/Audio/SoundscapeParser.cpp" line="32"/>
        <source>Failed to parse Soundscape VDF content</source>
        <translation>解析 Soundscape VDF 内容失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Audio/SoundscapeParser.cpp" line="42"/>
        <source>Failed to load Soundscape file</source>
        <translation>加载 Soundscape 文件失败</translation>
    </message>
</context>
<context>
    <name>Source1ImportTool</name>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="43"/>
        <source>Source 1 import tool path is invalid</source>
        <translation>Source 1 导入工具路径无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="48"/>
        <source>Source 1 import tool does not exist</source>
        <translation>Source 1 导入工具不存在</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="92"/>
        <source>source1import cancelled</source>
        <translation>source1import 已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="95"/>
        <source>source1import was cancelled</source>
        <translation>source1import 已被取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="97"/>
        <source>Source 1 import tool was cancelled</source>
        <translation>Source 1 导入工具已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="106"/>
        <source>source1import crashed: %1</source>
        <translation>source1import 崩溃：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="109"/>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="122"/>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="135"/>
        <source>source1import.exe</source>
        <translation>source1import.exe</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="110"/>
        <source>Source 1 import tool crashed</source>
        <translation>Source 1 导入工具崩溃</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="115"/>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="116"/>
        <source>Timed out</source>
        <translation>已超时</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="119"/>
        <source>source1import timed out after %1 ms</source>
        <translation>source1import 在 %1 毫秒后超时</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="123"/>
        <source>Source 1 import tool timed out</source>
        <translation>Source 1 导入工具执行超时</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="132"/>
        <source>source1import failed to start: %1</source>
        <translation>source1import 启动失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="136"/>
        <source>Failed to start Source 1 import tool</source>
        <translation>Source 1 导入工具启动失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="170"/>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="171"/>
        <source>No matching files found</source>
        <translation>未找到匹配的文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="175"/>
        <source>No files found matching the specification</source>
        <translation>未找到与规格匹配的文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="181"/>
        <source>source1import returned failure with exit code %1</source>
        <translation>source1import 返回失败，退出码 %1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="182"/>
        <source>; </source>
        <translation>; </translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="188"/>
        <source>source1import failed: %1</source>
        <translation>source1import 失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="192"/>
        <source>Resource import failed: %1</source>
        <translation>资源导入失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="197"/>
        <source>Converted %1 asset(s)</source>
        <translation>已转换 %1 个资产</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/Source1ImportTool.cpp" line="207"/>
        <source>Successfully imported %1 asset(s)</source>
        <translation>成功导入 %1 个资产</translation>
    </message>
</context>
<context>
    <name>Source1ModelParser</name>
    <message>
        <location filename="../src/Domain/Model/Internal/VvdVtxReader.cpp" line="382"/>
        <source>Invalid or unsupported VVD vertex file header.</source>
        <translation>VVD 顶点文件头无效或不受支持。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Internal/VvdVtxReader.cpp" line="390"/>
        <source>Invalid or unsupported VTX topology file header.</source>
        <translation>VTX 拓扑文件头无效或不受支持。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Internal/VvdVtxReader.cpp" line="399"/>
        <source>VVD vertex buffer extends beyond end of file.</source>
        <translation>VVD 顶点缓冲区超出文件末尾。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Internal/PhyReader.cpp" line="153"/>
        <source>Invalid or corrupted PHY collision header.</source>
        <translation>PHY 碰撞文件头无效或已损坏。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Source1ModelParser.cpp" line="51"/>
        <source>MDL buffer is too small to contain a valid header.</source>
        <translation>MDL 缓冲区过小，无法包含有效文件头。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Source1ModelParser.cpp" line="57"/>
        <source>Invalid MDL file magic (expected IDST).</source>
        <translation>MDL 文件魔数无效（预期为 IDST）。</translation>
    </message>
    <message>
        <location filename="../src/Domain/Model/Source1ModelParser.cpp" line="63"/>
        <source>Unsupported Source 1 MDL version %1 (supported: 44-49).</source>
        <translation>不支持的 Source 1 MDL 版本 %1（支持范围：44-49）。</translation>
    </message>
</context>
<context>
    <name>SourceFileListBox</name>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="8"/>
        <source>FILES</source>
        <translation>文件列表</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="13"/>
        <source>Import referenced assets from VMF or BSP map files</source>
        <translation>从 VMF 或 BSP 地图文件导入引用的资源</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="98"/>
        <source>Add</source>
        <translation>添加</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="119"/>
        <source>Folder</source>
        <translation>文件夹</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="141"/>
        <source>Map</source>
        <translation>地图</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="163"/>
        <source>Clear</source>
        <translation>清空</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="264"/>
        <source>Drop files or folders here
or click Add / Folder / Map</source>
        <translation>将文件或文件夹拖放到此处
或点击“添加 / 文件夹 / 地图”</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="267"/>
        <source>Drop files or folders here
or click Add / Folder</source>
        <translation>将文件或文件夹拖放到此处
或点击“添加 / 文件夹”</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/components/SourceFileListBox.qml" line="269"/>
        <source>Drop files here
or click Add</source>
        <translation>拖入文件至此
或点击添加</translation>
    </message>
</context>
<context>
    <name>SteamGameLocator</name>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="47"/>
        <source>Invalid Steam library path</source>
        <translation type="unfinished">Steam 库路径无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="53"/>
        <source>Invalid Steam AppID</source>
        <translation type="unfinished">Steam AppID 无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="63"/>
        <source>App manifest file not found</source>
        <translation type="unfinished">未找到应用清单文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="72"/>
        <source>Failed to parse app manifest</source>
        <translation type="unfinished">解析应用清单失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="96"/>
        <source>Specified Steam directory does not exist or is not a directory</source>
        <translation type="unfinished">指定的 Steam 目录不存在或不是目录</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="106"/>
        <source>Failed to parse Steam library configuration</source>
        <translation type="unfinished">解析 Steam 库配置失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="125"/>
        <source>libraryfolders.vdf not found or invalid</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="134"/>
        <source>Failed to parse libraryfolders.vdf</source>
        <translation type="unfinished">解析 libraryfolders.vdf 失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="201"/>
        <source>Field &apos;installdir&apos; not found in app manifest</source>
        <translation type="unfinished">应用清单中未找到 &apos;installdir&apos; 字段</translation>
    </message>
    <message>
        <location filename="../src/Domain/Game/SteamGameLocator.cpp" line="212"/>
        <source>Field &apos;name&apos; not found in app manifest</source>
        <translation type="unfinished">应用清单中未找到 &apos;name&apos; 字段</translation>
    </message>
</context>
<context>
    <name>SteamLibraryDetector</name>
    <message>
        <location filename="../src/Application/Environment/Internal/SteamLibraryDetector.cpp" line="78"/>
        <source>No Steam installation found on host system</source>
        <translation>主机系统上未找到 Steam 安装</translation>
    </message>
    <message>
        <source>Specified Steam directory does not exist or is not a directory</source>
        <translation type="vanished">指定的 Steam 目录不存在或不是目录</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/Internal/SteamLibraryDetector.cpp" line="94"/>
        <source>No Steam installation found on system</source>
        <translation>系统上未找到 Steam 安装</translation>
    </message>
    <message>
        <source>steamapps/libraryfolders.vdf</source>
        <translation type="vanished">steamapps/libraryfolders.vdf</translation>
    </message>
    <message>
        <source>Failed to parse Steam library configuration</source>
        <translation type="vanished">解析 Steam 库配置失败</translation>
    </message>
    <message>
        <source>steamapps</source>
        <translation type="vanished">steamapps</translation>
    </message>
    <message>
        <source>Failed to parse libraryfolders.vdf</source>
        <translation type="vanished">解析 libraryfolders.vdf 失败</translation>
    </message>
    <message>
        <source>Invalid Steam library path</source>
        <translation type="vanished">Steam 库路径无效</translation>
    </message>
    <message>
        <source>Invalid Steam AppID</source>
        <translation type="vanished">Steam AppID 无效</translation>
    </message>
    <message>
        <source>steamapps/appmanifest_%1.acf</source>
        <translation type="vanished">steamapps/appmanifest_%1.acf</translation>
    </message>
    <message>
        <source>App manifest file not found</source>
        <translation type="vanished">未找到应用清单文件</translation>
    </message>
    <message>
        <source>Failed to parse app manifest</source>
        <translation type="vanished">解析应用清单失败</translation>
    </message>
    <message>
        <source>Field &apos;installdir&apos; not found in app manifest</source>
        <translation type="vanished">应用清单中未找到 &apos;installdir&apos; 字段</translation>
    </message>
    <message>
        <source>Field &apos;name&apos; not found in app manifest</source>
        <translation type="vanished">应用清单中未找到 &apos;name&apos; 字段</translation>
    </message>
</context>
<context>
    <name>SteamService</name>
    <message>
        <location filename="../src/Application/Environment/SteamService.cpp" line="17"/>
        <location filename="../src/Application/Environment/SteamService.cpp" line="37"/>
        <source>Steam validation failed</source>
        <translation>Steam 校验失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/SteamService.cpp" line="33"/>
        <source>No primary AppID registered for game type</source>
        <translation>该游戏类型未注册主 AppID</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/SteamService.cpp" line="50"/>
        <source>Invalid Steam AppID</source>
        <translation>Steam AppID 无效</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/SteamService.cpp" line="64"/>
        <source>Failed to open Steam validation URL</source>
        <translation>打开 Steam 校验 URL 失败</translation>
    </message>
</context>
<context>
    <name>TextureBlur</name>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/TextureBlur.cpp" line="54"/>
        <location filename="../src/Domain/Material/TextureProcess/TextureBlur.cpp" line="131"/>
        <location filename="../src/Domain/Material/TextureProcess/TextureBlur.cpp" line="178"/>
        <source>source texture is not valid</source>
        <translation>源纹理无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/TextureBlur.cpp" line="59"/>
        <source>invalid blur parameters</source>
        <translation>模糊参数无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureProcess/TextureBlur.cpp" line="80"/>
        <source>failed to allocate blur output</source>
        <translation>模糊输出分配失败</translation>
    </message>
</context>
<context>
    <name>TextureIO</name>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="90"/>
        <source>texture path is empty or invalid</source>
        <translation>纹理路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="95"/>
        <source>texture file not found</source>
        <translation>找不到纹理文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="103"/>
        <source>unsupported texture file extension</source>
        <translation>不支持的纹理文件扩展名</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="127"/>
        <source>failed to decode image file</source>
        <translation>图像文件解码失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="137"/>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="168"/>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="175"/>
        <source>image has invalid dimensions</source>
        <translation>图像尺寸无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="219"/>
        <source>failed to allocate RGBA8888 image</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="268"/>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="330"/>
        <source>destination path is empty or invalid</source>
        <translation>目标路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="209"/>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="273"/>
        <source>texture image is not valid</source>
        <translation>纹理图像无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="280"/>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="342"/>
        <source>unsupported texture write extension</source>
        <translation>不支持的纹理写入扩展名</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="159"/>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="335"/>
        <source>image is null or has invalid dimensions</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <source>failed to create destination directory</source>
        <translation type="obsolete">创建目标目录失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TextureIO.cpp" line="360"/>
        <source>failed to write PNG file</source>
        <translation>PNG 文件写入失败</translation>
    </message>
</context>
<context>
    <name>TgaCodec</name>
    <message>
        <location filename="../src/Domain/Material/TgaCodec.cpp" line="151"/>
        <source>TGA file path is empty or invalid</source>
        <translation>TGA 文件路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TgaCodec.cpp" line="156"/>
        <source>TGA file not found</source>
        <translation>找不到 TGA 文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TgaCodec.cpp" line="174"/>
        <source>unsupported or malformed TGA header</source>
        <translation>TGA 文件头不受支持或已损坏</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TgaCodec.cpp" line="180"/>
        <source>TGA image has zero dimensions</source>
        <translation>TGA 图像尺寸为零</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TgaCodec.cpp" line="192"/>
        <source>unsupported TGA bit depth</source>
        <translation>不支持的 TGA 位深</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/TgaCodec.cpp" line="200"/>
        <source>TGA pixel data is truncated or corrupted</source>
        <translation>TGA 像素数据被截断或损坏</translation>
    </message>
    <message>
        <source>TGA destination path is empty or invalid</source>
        <translation type="vanished">TGA 目标路径为空或无效</translation>
    </message>
    <message>
        <source>image is empty or dimensions exceed TGA limits</source>
        <translation type="vanished">图像为空或尺寸超出 TGA 限制</translation>
    </message>
</context>
<context>
    <name>ToolErrors</name>
    <message>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="52"/>
        <source>Executable not found: %1</source>
        <translation>未找到可执行文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="63"/>
        <source>%1 execution failed with exit code %2</source>
        <translation>%1 执行失败，退出码 %2</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="73"/>
        <source>%1 execution timed out</source>
        <translation>%1 执行超时</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="83"/>
        <source>%1 crashed during execution</source>
        <translation>%1 在执行期间崩溃</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="93"/>
        <source>Found no files matching specification: %1</source>
        <translation>未找到符合规格的文件：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="99"/>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="103"/>
        <source>Source1Import failed</source>
        <translation>Source1Import 失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="109"/>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="113"/>
        <source>ResourceCompiler failed</source>
        <translation>ResourceCompiler 失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="119"/>
        <location filename="../src/Domain/Tool/ToolErrors.h" line="123"/>
        <source>Failed to parse tool output</source>
        <translation>解析工具输出失败</translation>
    </message>
</context>
<context>
    <name>ToolLogWindow</name>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="50"/>
        <source>External Tool Log - %1</source>
        <translation>外部工具日志 - %1</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="70"/>
        <source>Open log file</source>
        <translation>打开日志文件</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="80"/>
        <source>Copy all</source>
        <translation>全部复制</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="89"/>
        <source>Auto-scroll</source>
        <translation>自动滚动</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="126"/>
        <source>PENDING</source>
        <translation>等待中</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="127"/>
        <source>RUNNING</source>
        <translation>运行中</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="128"/>
        <source>COMPLETED</source>
        <translation>已完成</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="129"/>
        <source>FAILED</source>
        <translation>失败</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="130"/>
        <source>CANCELLED</source>
        <translation>已取消</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="131"/>
        <source>SKIPPED</source>
        <translation>已跳过</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="132"/>
        <source>UNKNOWN</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="140"/>
        <source>Lines: %1</source>
        <translation>行数：%1</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="162"/>
        <source>CMD:</source>
        <translation>命令：</translation>
    </message>
    <message>
        <location filename="../src/qml/cs2importer/ToolLogWindow.qml" line="214"/>
        <source>Earlier %1 log line(s) omitted from view. Open the log file for full history.</source>
        <translation>已从视图中省略较早的 %1 行日志，请打开日志文件查看完整记录。</translation>
    </message>
</context>
<context>
    <name>VmtParser</name>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="398"/>
        <source>Failed to parse VMT KeyValues syntax</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="413"/>
        <source>VMT content does not contain a root shader section</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="199"/>
        <source>Patch VMT is missing a required &apos;include&apos; directive</source>
        <translation>Patch VMT 缺少必需的 include 指令</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="210"/>
        <source>Patch VMT contains an invalid &apos;include&apos; path: %1</source>
        <translation>Patch VMT 包含无效的 include 路径：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="247"/>
        <source>Cyclic Patch VMT include detected</source>
        <translation>检测到 Patch VMT 循环引用</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="256"/>
        <source>Patch VMT include depth exceeds maximum limit (%1)</source>
        <translation>Patch VMT 继承深度超过最大限制（%1）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="274"/>
        <source>Failed to load included parent VMT &apos;%1&apos;</source>
        <translation>加载引用的父级 VMT 失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="308"/>
        <source>Ignoring non-standard top-level parameter &apos;%1&apos; in Patch VMT</source>
        <translation>已忽略 Patch VMT 中的非标准顶层参数“%1”</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="325"/>
        <source>Ignoring unknown section &apos;%1&apos; in Patch VMT</source>
        <translation>已忽略 Patch VMT 中的未知子块“%1”</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="342"/>
        <source>Patch shader requires an include resolver and was not flattened</source>
        <translation>Patch 着色器需要提供 include 解析回调，当前未展平</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="675"/>
        <source>VMAT file uses KV3 format and does not contain a legacy_import block</source>
        <translation>VMAT 文件为 KV3 格式，不包含 legacy_import 块</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="691"/>
        <source>Failed to parse VMAT KeyValues syntax</source>
        <translation>解析 VMAT KeyValues 语法失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VmtParser.cpp" line="699"/>
        <source>VMAT file does not contain a valid legacy_import block</source>
        <translation>VMAT 文件不包含有效的 legacy_import 块</translation>
    </message>
</context>
<context>
    <name>VpcfKv3Writer</name>
    <message>
        <location filename="../src/Domain/Particle/VpcfKv3Writer.cpp" line="225"/>
        <source>Failed to write VPCF file &apos;%1&apos;</source>
        <translation>写入 VPCF 文件“%1”失败</translation>
    </message>
</context>
<context>
    <name>VpkArchiveIndex</name>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="48"/>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="211"/>
        <source>Archive index file path is empty or invalid</source>
        <translation>归档索引文件路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="55"/>
        <source>Archive index file does not exist</source>
        <translation>归档索引文件不存在</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="62"/>
        <source>Failed to open archive index file for reading: %1</source>
        <translation>无法打开归档索引文件进行读取：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="71"/>
        <source>Archive index file is smaller than minimum header size</source>
        <translation>归档索引文件小于最小头大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="84"/>
        <source>Failed to read archive index magic header</source>
        <translation>读取归档索引魔数头失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="90"/>
        <source>Archive index file has invalid magic header</source>
        <translation>归档索引文件具有无效的魔数头</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="99"/>
        <source>Failed to read archive index version</source>
        <translation>读取归档索引版本号失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="105"/>
        <source>Archive index file version mismatch (expected %1, got %2)</source>
        <translation>归档索引文件版本不匹配（预期 %1，实际为 %2）</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="115"/>
        <source>Failed to read archive index SHA-256 header</source>
        <translation>读取归档索引 SHA-256 头失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="123"/>
        <source>Archive index header contains an invalid SHA-256 digest</source>
        <translation>归档索引头包含无效的 SHA-256 摘要</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="130"/>
        <source>Archive index SHA-256 header does not match expected digest</source>
        <translation>归档索引 SHA-256 头与预期摘要不匹配</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="139"/>
        <source>Failed to read archive index entry count</source>
        <translation>读取归档索引条目数量失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="147"/>
        <source>Archive index entry count exceeds maximum possible records for file size</source>
        <translation>归档索引条目数量超出文件大小对应的最大可能记录数</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="158"/>
        <source>Archive index data stream is truncated</source>
        <translation>归档索引数据流被截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="167"/>
        <source>Failed to read archive index entry length</source>
        <translation>读取归档索引条目长度失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="175"/>
        <source>Archive index entry length is invalid or exceeds remaining file size</source>
        <translation>归档索引条目长度无效或超出剩余文件大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="185"/>
        <source>Failed to read archive index entry payload</source>
        <translation>读取归档索引条目内容失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="197"/>
        <source>Archive index data stream is corrupted or contains trailing data</source>
        <translation>归档索引数据流已损坏或包含多余尾部数据</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="217"/>
        <source>Archive index does not contain a valid SHA-256 digest</source>
        <translation>归档索引不包含有效的 SHA-256 摘要</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="224"/>
        <source>Archive index entry count exceeds maximum supported format limit</source>
        <translation>归档索引条目数量超出支持的格式上限</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="243"/>
        <source>Failed to access atomic output device for archive index</source>
        <translation>无法访问归档索引的原子写入输出设备</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="258"/>
        <source>Failed to write SHA-256 header to archive index</source>
        <translation>向归档索引写入 SHA-256 头失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="270"/>
        <source>Archive index entry exceeds maximum supported UTF-8 byte length</source>
        <translation>归档索引条目超出支持的最大 UTF-8 字节长度</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="280"/>
        <source>Failed to write entry data to archive index</source>
        <translation>向归档索引写入条目数据失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndex.cpp" line="288"/>
        <source>Stream write failed while writing archive index</source>
        <translation>写入归档索引时数据流写入失败</translation>
    </message>
</context>
<context>
    <name>VpkIndex</name>
    <message>
        <source>Index file path is empty or invalid</source>
        <translation type="vanished">索引文件路径为空或无效</translation>
    </message>
    <message>
        <source>Security boundary violation: Index file &apos;%1&apos; is not within expected base directory &apos;%2&apos;</source>
        <translation type="vanished">安全边界违规：索引文件“%1”不在预期的基目录“%2”内</translation>
    </message>
    <message>
        <source>Failed to create directory for index file: %1</source>
        <translation type="vanished">为索引文件创建目录失败：%1</translation>
    </message>
    <message>
        <source>VPK archive count exceeds maximum supported format limit (65535)</source>
        <translation type="vanished">VPK 归档数量超出支持的格式上限 (65535)</translation>
    </message>
    <message>
        <source>Entry count exceeds maximum supported format limit</source>
        <translation type="vanished">条目数量超出支持的格式上限</translation>
    </message>
    <message>
        <source>Native stem count exceeds maximum supported format limit</source>
        <translation type="vanished">原生主干名数量超出支持的格式上限</translation>
    </message>
    <message>
        <source>Failed to open index file for writing: %1</source>
        <translation type="vanished">无法打开索引文件进行写入：%1</translation>
    </message>
    <message>
        <source>Security boundary violation: Index file &apos;%1&apos; escaped expected base directory &apos;%2&apos; via reparse point or symlink</source>
        <translation type="vanished">安全边界违规：索引文件“%1”经由重解析点或符号链接逃逸出预期的基目录“%2”</translation>
    </message>
    <message>
        <source>Stream write failed while writing index data</source>
        <translation type="vanished">写入索引数据时数据流写入失败</translation>
    </message>
    <message>
        <source>Index file does not exist</source>
        <translation type="vanished">索引文件不存在</translation>
    </message>
    <message>
        <source>Failed to open index file for reading: %1</source>
        <translation type="vanished">无法打开索引文件进行读取：%1</translation>
    </message>
    <message>
        <source>Index file is smaller than minimum header size</source>
        <translation type="vanished">索引文件小于最小头大小</translation>
    </message>
    <message>
        <source>Index file has invalid magic header</source>
        <translation type="vanished">索引文件具有无效的魔数头</translation>
    </message>
    <message>
        <source>Index file version mismatch (expected %1, got %2)</source>
        <translation type="vanished">索引文件版本不匹配（预期 %1，实际为 %2）</translation>
    </message>
    <message>
        <source>VPK archive count exceeds maximum possible records for file size</source>
        <translation type="vanished">VPK 归档数量超出文件大小对应的最大可能记录数</translation>
    </message>
    <message>
        <source>Entry count exceeds maximum possible entries for file size</source>
        <translation type="vanished">条目数量超出文件大小对应的最大可能条目数</translation>
    </message>
    <message>
        <source>Native stem count exceeds maximum possible stems for file size</source>
        <translation type="vanished">原生主干名数量超出文件大小对应的最大可能主干数</translation>
    </message>
    <message>
        <source>Failed to deserialize index: data stream is corrupted or truncated</source>
        <translation type="vanished">反序列化索引失败：数据流损坏或被截断</translation>
    </message>
</context>
<context>
    <name>VpkIndexBuilder</name>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="107"/>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="118"/>
        <source>VPK index building cancelled</source>
        <translation>VPK 索引构建已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="129"/>
        <source>Skipping missing VPK: %1</source>
        <translation>跳过缺失的 VPK：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="50"/>
        <source>Indexing VPK: %1</source>
        <translation>正在索引 VPK：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="23"/>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="93"/>
        <source>VPK archive indexing cancelled</source>
        <translation>VPK 归档索引构建已取消</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="35"/>
        <source>Failed to compute SHA-256 for VPK: %1</source>
        <translation>计算 VPK 的 SHA-256 失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="43"/>
        <source>Invalid precomputed SHA-256 hash</source>
        <translation>预计算的 SHA-256 哈希无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="61"/>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="141"/>
        <source>Failed to parse VPK archive: %1</source>
        <translation>解析 VPK 归档失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="72"/>
        <source>Failed to list entries in VPK archive: %1</source>
        <translation>列举 VPK 归档条目失败：%1</translation>
    </message>
    <message>
        <location filename="../src/Domain/Package/VpkIndexBuilder.cpp" line="160"/>
        <source>VPK index built successfully: %1 archives, %2 total entries</source>
        <translation>VPK 索引构建成功：%1 个归档，共 %2 个条目</translation>
    </message>
</context>
<context>
    <name>VpkIndexService</name>
    <message>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="133"/>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="219"/>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="304"/>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="311"/>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="389"/>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="405"/>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="502"/>
        <source>Index build cancelled</source>
        <translation>索引构建已取消</translation>
    </message>
    <message>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="61"/>
        <source>Failed to resolve archive index cache path</source>
        <translation>解析归档索引缓存路径失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="425"/>
        <source>Failed to compute SHA-256 for VPK: %1</source>
        <translation>计算 VPK 的 SHA-256 失败：%1</translation>
    </message>
    <message>
        <source>Failed to build VPK index for %1</source>
        <translation type="vanished">为 %1 构建 VPK 索引失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="600"/>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="644"/>
        <location filename="../src/Application/Package/VpkIndexService.cpp" line="694"/>
        <source>VpkIndexService instance must be managed by std::shared_ptr to start async operations</source>
        <translation>VpkIndexService 实例必须由 std::shared_ptr 管理才能启动异步操作</translation>
    </message>
    <message>
        <source>CS2 base path is invalid or empty</source>
        <translation type="vanished">CS2 基目录路径无效或为空</translation>
    </message>
    <message>
        <source>CS2 gameinfo.gi not found at %1</source>
        <translation type="vanished">在 %1 未找到 CS2 gameinfo.gi</translation>
    </message>
    <message>
        <source>Failed to parse CS2 gameinfo.gi</source>
        <translation type="vanished">解析 CS2 gameinfo.gi 失败</translation>
    </message>
    <message>
        <source>Game path is invalid or empty</source>
        <translation type="vanished">游戏路径无效或为空</translation>
    </message>
    <message>
        <source>gameinfo.txt not found at %1</source>
        <translation type="vanished">在 %1 未找到 gameinfo.txt</translation>
    </message>
    <message>
        <source>Failed to parse gameinfo.txt</source>
        <translation type="vanished">解析 gameinfo.txt 失败</translation>
    </message>
</context>
<context>
    <name>VpkSignatureLeaseService</name>
    <message>
        <location filename="../src/Application/Environment/VpkSignatureLeaseService.cpp" line="50"/>
        <source>Failed to update VPK signature lease</source>
        <translation>更新 VPK 签名租约失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/VpkSignatureLeaseService.cpp" line="57"/>
        <source>Failed to acquire VPK signature lease</source>
        <translation>获取 VPK 签名租约失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/VpkSignatureLeaseService.cpp" line="69"/>
        <source>VPK signature lease retry failed</source>
        <translation>重试 VPK 签名租约失败</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/VpkSignatureLeaseService.cpp" line="92"/>
        <source>No active CS2 installation to retry leasing</source>
        <translation>没有可重试租约的有效 CS2 安装</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/VpkSignatureLeaseService.cpp" line="102"/>
        <source>CS2 base directory is invalid or does not exist</source>
        <translation>CS2 根目录无效或不存在</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/VpkSignatureLeaseService.cpp" line="122"/>
        <source>vpk.signatures does not exist at expected path</source>
        <translation>vpk.signatures 不在预期路径上</translation>
    </message>
    <message>
        <location filename="../src/Application/Environment/VpkSignatureLeaseService.cpp" line="137"/>
        <source>Target vpk.signatures is not a regular file</source>
        <translation>目标 vpk.signatures 不是常规文件</translation>
    </message>
</context>
<context>
    <name>VtexBuilder</name>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="45"/>
        <source>Texture input path must not be empty</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="53"/>
        <source>Texture input path contains invalid characters</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="63"/>
        <source>Texture input path must be relative and must not contain a drive specifier</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="72"/>
        <source>Texture input path must use forward slashes</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="81"/>
        <source>Texture input path must be a relative file path</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="92"/>
        <source>Texture input path must not contain empty or parent traversal segments</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="113"/>
        <source>MKS frame file name must not contain whitespace or parentheses</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="410"/>
        <source>Unsupported VTEX preset</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="472"/>
        <source>Multi-frame MKS requires at least one frame file</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="508"/>
        <source>Sheet image dimensions must be positive</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="516"/>
        <source>Sheet metadata must contain at least one sequence</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtexBuilder.cpp" line="525"/>
        <source>Sheet sequence must contain at least one frame</source>
        <translation type="unfinished"></translation>
    </message>
</context>
<context>
    <name>VtfCodec</name>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="541"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1449"/>
        <source>VTF file is too small to contain a valid header</source>
        <translation>VTF 文件过小，无法包含有效头部</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1348"/>
        <source>VTF file size exceeds safe reading limits</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1357"/>
        <source>Failed to read VTF file</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1458"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1470"/>
        <source>Failed to read VTF header</source>
        <translation>读取 VTF 头部失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="550"/>
        <source>Invalid VTF file signature</source>
        <translation>无效的 VTF 文件签名</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="559"/>
        <source>Unsupported VTF version</source>
        <translation>不支持的 VTF 版本</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="570"/>
        <source>Invalid VTF header size</source>
        <translation>无效的 VTF 头部大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="593"/>
        <source>VTF image dimensions or mip count are zero</source>
        <translation>VTF 图像尺寸或 Mip 层数为零</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="631"/>
        <source>Unsupported VTF pixel format</source>
        <translation>不支持的 VTF 像素格式</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="645"/>
        <source>VTF image data offset exceeds file size</source>
        <translation>VTF 图像数据偏移超出文件大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="654"/>
        <source>VTF resource directory exceeds header size</source>
        <translation>VTF 资源目录超出头部大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1616"/>
        <source>VTF sheet resource block is truncated</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1625"/>
        <source>VTF sheet resource size is invalid</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1640"/>
        <source>Unsupported VTF sheet resource version</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1652"/>
        <source>VTF sheet sequence header is truncated</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1667"/>
        <source>VTF sheet frame data is truncated</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <source>Failed to read VTF resource directory</source>
        <translation type="vanished">读取 VTF 资源目录失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="671"/>
        <source>VTF resource offset exceeds file size</source>
        <translation>VTF 资源偏移超出文件大小</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="709"/>
        <source>VTF file contains no image data resource</source>
        <translation>VTF 文件不包含图像数据资源</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="760"/>
        <source>Requested VTF slice index is out of range</source>
        <translation type="unfinished"></translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="774"/>
        <source>VTF mip 0 dimensions exceed safe decoding limits</source>
        <translation>VTF Mip 0 尺寸超出安全解码限制</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="783"/>
        <source>VTF AXC resource table is unexpectedly large</source>
        <translation>VTF AXC 资源表异常过大</translation>
    </message>
    <message>
        <source>Failed to read VTF AXC compression table</source>
        <translation type="vanished">读取 VTF AXC 压缩表失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="805"/>
        <source>Zstd-compressed VTF textures are not supported</source>
        <translation>不支持 Zstd 压缩的 VTF 纹理</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="811"/>
        <source>Unsupported VTF auxiliary compression method</source>
        <translation>不支持的 VTF 辅助压缩方式</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="789"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="821"/>
        <source>VTF AXC compression table is truncated</source>
        <translation>VTF AXC 压缩表已截断</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="838"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="853"/>
        <source>VTF AXC compressed image block is out of bounds</source>
        <translation>VTF AXC 压缩图像块越界</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="862"/>
        <source>VTF mip 0 volume exceeds safe decoding limits</source>
        <translation>VTF Mip 0 体积超出安全解码限制</translation>
    </message>
    <message>
        <source>Failed to read compressed VTF image data</source>
        <translation type="vanished">读取压缩 VTF 图像数据失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="877"/>
        <source>Failed to initialize zlib decoder for VTF</source>
        <translation>初始化 VTF zlib 解码器失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="886"/>
        <source>Failed to decompress VTF AXC image data</source>
        <translation>解压 VTF AXC 图像数据失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="909"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="925"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="948"/>
        <source>VTF image data is truncated or corrupted</source>
        <translation>VTF 图像数据已截断或损坏</translation>
    </message>
    <message>
        <source>Failed to read VTF mip 0 image data</source>
        <translation type="vanished">读取 VTF Mip 0 图像数据失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1327"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1428"/>
        <source>VTF file path is empty or invalid</source>
        <translation>VTF 文件路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1332"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1433"/>
        <source>VTF file not found</source>
        <translation>未找到 VTF 文件</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1340"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1441"/>
        <source>Failed to open VTF file</source>
        <translation>打开 VTF 文件失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="724"/>
        <source>VTF image dimensions exceed safe decoding limits</source>
        <translation>VTF 图像尺寸超出安全解码限制</translation>
    </message>
    <message>
        <source>failed to parse VTF file</source>
        <translation type="vanished">VTF 文件解析失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1516"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1549"/>
        <location filename="../src/Domain/Material/VtfCodec.cpp" line="1574"/>
        <source>VTF image data is missing or has unexpected size</source>
        <translation>VTF 图像数据缺失或尺寸异常</translation>
    </message>
</context>
<context>
    <name>VtfConverter</name>
    <message>
        <source>VTF file path is empty or invalid</source>
        <translation type="vanished">VTF 文件路径为空或无效</translation>
    </message>
    <message>
        <source>VTF file not found</source>
        <translation type="vanished">未找到 VTF 文件</translation>
    </message>
    <message>
        <source>failed to decode VTF image or encode to target format</source>
        <translation type="vanished">解码 VTF 图像或编码为目标格式失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfConverter.cpp" line="100"/>
        <source>Failed to open memory buffer for image encoding</source>
        <translation>打开用于图像编码的内存缓冲区失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfConverter.cpp" line="83"/>
        <source>Failed to encode VTF image to target format</source>
        <translation>将 VTF 图像编码为目标格式失败</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfConverter.cpp" line="236"/>
        <location filename="../src/Domain/Material/VtfConverter.cpp" line="256"/>
        <source>Unsupported target image format</source>
        <translation>不支持的目标图像格式</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfConverter.cpp" line="249"/>
        <source>destination image path is empty or invalid</source>
        <translation>目标图像路径为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Domain/Material/VtfConverter.cpp" line="310"/>
        <source>Failed to write converted VTF image to disk</source>
        <translation>将转换后的 VTF 图像写入磁盘失败</translation>
    </message>
    <message>
        <source>Security boundary violation: Destination image &apos;%1&apos; is not within expected base directory &apos;%2&apos;</source>
        <translation type="vanished">安全边界违规：目标图像“%1”不在预期的基目录“%2”内</translation>
    </message>
</context>
<context>
    <name>VtfExtractor</name>
    <message>
        <location filename="../src/Workflow/Common/VtfExtractor.cpp" line="19"/>
        <source>VTF extraction cancelled</source>
        <translation>VTF 提取已取消</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/VtfExtractor.cpp" line="25"/>
        <source>relative VTF path is empty</source>
        <translation>VTF 相对路径为空</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/VtfExtractor.cpp" line="30"/>
        <source>destination image directory is empty or invalid</source>
        <translation>目标图像目录为空或无效</translation>
    </message>
    <message>
        <location filename="../src/Workflow/Common/VtfExtractor.cpp" line="47"/>
        <source>destination image path traverses outside destination directory</source>
        <translation>目标图像路径越界逃逸出目标目录</translation>
    </message>
</context>
</TS>
