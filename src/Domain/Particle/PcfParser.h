#pragma once

#include <QString>

#include <cstddef>
#include <span>

#include "Core/Result/Result.h"
#include "Domain/Particle/DmxDocument.h"
#include "Domain/Particle/PcfDocument.h"

namespace Domain::Particle {

/**
 * @brief Pure in-memory Source 1 PCF parser producing strongly typed PcfDocument models.
 */
class PcfParser {
public:
    static Core::Result<PcfDocument> parse(
        std::span<const std::byte> data,
        const QString& virtualPath = {});

    static Core::Result<PcfDocument> parseDocument(
        const DmxDocument& dmx,
        const QString& virtualPath = {});
};

} // namespace Domain::Particle
