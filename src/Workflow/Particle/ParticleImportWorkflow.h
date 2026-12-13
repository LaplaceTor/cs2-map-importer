#pragma once

#include "ParticleImportOptions.h"
#include "Workflow/Common/ImportContext.h"
#include "Core/Result/Result.h"

namespace Workflow::Particle {

/**
 * @brief Orchestrates the native C++20 particle import and compilation pipeline.
 *
 * Execution Pipeline (zero source1import.exe):
 * 1. Parse Input PCFs & Cross-PCF Closure: parses DMX/PCF files and resolves child/fallback dependencies.
 * 2. Material & Texture Export: parses VMTs, reuses CS2 native textures, and exports custom VTFs/sheets/subrects.
 * 3. Model Dependency Import: reuses CS2 native/addon models and delegates custom C_OP_RenderModels to ModelImportWorkflow.
 * 4. Native Translation: translates systems to format:vpcf66 (m_nBehaviorVersion = 12) and writes atomically.
 * 5. Compilation: compiles all generated .vtex/.vmat/.vmdl/.vpcf in a single ResourceCompilerTool batch.
 * 6. Result Aggregation & Cleanup: supports Partial Success with full rollback on cancellation or zero compiled outputs.
 *
 * Cooperative cancellation and structured logging are unified via Common::ImportContext.
 */
class ParticleImportWorkflow {
public:
    ParticleImportWorkflow() = default;

    /**
     * @brief Executes the complete particle import and compilation workflow.
     */
    Core::Result<ParticleImportWorkflowResult> execute(
        const ParticleImportOptions& options,
        const Common::ImportContext& context = Common::ImportContext{});

    /**
     * @brief Static convenience helper for running the workflow.
     */
    static Core::Result<ParticleImportWorkflowResult> run(
        const ParticleImportOptions& options,
        const Common::ImportContext& context = Common::ImportContext{})
    {
        ParticleImportWorkflow workflow;
        return workflow.execute(options, context);
    }
};

} // namespace Workflow::Particle
