#pragma once

#include <QString>

#include <cstddef>
#include <span>

#include "Core/Result/Result.h"
#include "Domain/Particle/DmxDocument.h"

namespace Domain::Particle {

/**
 * @brief Pure in-memory C++20 decoder for Valve DMX binary formats v1 through v5.
 *
 * Handles all Source 1 PCF DMX variations (encoding versions 1..5, pcf format 1 & 2)
 * with strict bounds checking and zero external process dependencies.
 */
class DmxBinaryReader {
public:
    static Core::Result<DmxDocument> parse(
        std::span<const std::byte> data,
        const QString& virtualFileName = {});
};

} // namespace Domain::Particle
