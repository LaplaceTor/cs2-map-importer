#pragma once

#include "Core/Async/CancellationToken.h"
#include "Core/Result/Result.h"
#include "Domain/Model/ModelTypes.h"
#include <QByteArrayView>
#include <QStringList>
#include <QVector>

namespace Domain::Model::Internal {

/**
 * @brief Reads Source 1 .phy (VPhysics / IVP Compact Surface) collision hulls,
 *        ragdoll solid metadata, and ragdoll constraints.
 */
class PhyReader {
public:
    static Core::Result<ModelPhysicsData> read(
        QByteArrayView phyBytes,
        const QVector<ModelBone>& bones,
        QStringList& warnings,
        const Core::Async::CancellationToken& token);
};

} // namespace Domain::Model::Internal
