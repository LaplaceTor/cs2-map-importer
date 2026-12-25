qt_add_library(cs2importer_workflow STATIC
    Common/ImportContext.h
    Common/AssetLocator.h
    Common/AssetLocator.cpp
    Common/AssetExtractor.h
    Common/AssetExtractor.cpp
    Common/BspDecompileWorkflow.h
    Common/BspDecompileWorkflow.cpp
    Common/BspEmbeddedExtractor.h
    Common/BspEmbeddedExtractor.cpp
    Common/VtfExtractor.h
    Common/VtfExtractor.cpp
    Common/MultiSourceAssetReader.h
    Common/MultiSourceAssetReader.cpp
    Common/ArtifactRollbackTracker.h
    Common/ArtifactRollbackTracker.cpp
    Common/ResourceCompileHelper.h
    Common/ResourceCompileHelper.cpp
    Common/VtexAssetExporter.h
    Common/VtexAssetExporter.cpp
    Particle/ParticleImportOptions.h
    Particle/ParticleImportWorkflow.h
    Particle/ParticleImportWorkflow.cpp
    Material/MaterialConvertOptions.h
    Material/MaterialConvertWorkflow.h
    Material/MaterialConvertWorkflow.cpp
    Model/ModelImportOptions.h
    Model/ModelImportWorkflow.h
    Model/ModelImportWorkflow.cpp
    Soundscape/SoundscapeConvertOptions.h
    Soundscape/SoundscapeConvertWorkflow.h
    Soundscape/SoundscapeConvertWorkflow.cpp
)

target_link_libraries(cs2importer_workflow PUBLIC
    cs2importer_domain
    cs2importer_core
    Qt6::Core
)

target_include_directories(cs2importer_workflow PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)
