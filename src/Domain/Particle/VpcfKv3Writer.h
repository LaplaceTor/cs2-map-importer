#pragma once

#include <QString>

#include "Core/Path/FilesystemPath.h"
#include "Core/Result/Result.h"
#include "Domain/Particle/VpcfDocument.h"

namespace Domain::Particle {

/**
 * @brief Deterministic CS2 vpcf66 KV3 text serializer and atomic file writer.
 */
class VpcfKv3Writer {
public:
    static constexpr const char* kVpcf66Header =
        "<!-- kv3 encoding:text:version{e21c7f3c-8a33-41c5-9977-a76d3a32aa0d} "
        "format:vpcf66:version{dd571be4-586e-4f41-8b2d-5bbc969e1c53} -->";

    /**
     * @brief Serializes a KV3 root object with the vpcf66 header to UTF-8 QString text.
     */
    static QString writeToString(const Kv3Object& root);

    /**
     * @brief Atomically writes a vpcf66 KV3 file using AtomicFile with kernel-handle base-dir validation.
     */
    static Core::Result<void> writeToFile(
        const Kv3Object& root,
        const Core::Path::FilesystemPath& destPath,
        const Core::Path::FilesystemPath& expectedBaseDir = {});
};

} // namespace Domain::Particle
