#pragma once

#include "Core/Result/Result.h"
#include "Workflow/Common/ImportContext.h"
#include "Workflow/Model/ModelImportOptions.h"

namespace Workflow::Model {

/**
 * @brief Orchestrates native in-process Source 1 (.mdl/.vvd/.dx90.vtx/.phy/.ani)
 *        to CS2 (Binary FBX 7.4 + format:modeldoc41 .vmdl + PBR .vmat) model import
 *        and batched ResourceCompilerTool compilation.
 */
class ModelImportWorkflow {
public:
    ModelImportWorkflow() = default;

    /**
     * @brief Executes the 7-stage native model import and compilation pipeline.
     */
    Core::Result<ModelImportResult> execute(
        const ModelImportOptions& options,
        const Common::ImportContext& context = Common::ImportContext{});

    /**
     * @brief Static convenience helper for running the workflow.
     */
    static Core::Result<ModelImportResult> run(
        const ModelImportOptions& options,
        const Common::ImportContext& context = Common::ImportContext{})
    {
        ModelImportWorkflow workflow;
        return workflow.execute(options, context);
    }
};

} // namespace Workflow::Model
