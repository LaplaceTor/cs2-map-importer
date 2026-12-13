#pragma once

#include <QString>
#include <QStringList>
#include <QStringView>
#include <QVector>

#include <cstdint>

#include "Domain/Particle/DmxDocument.h"

namespace Domain::Particle {

/**
 * @brief Operator slot classification within a Source 1 DmeParticleSystemDefinition.
 */
enum class PcfOperatorSlot : int {
    Renderer = 0,
    Operator = 1,
    Initializer = 2,
    Emitter = 3,
    Force = 4,
    Constraint = 5,
};

struct PcfOperator {
    PcfOperatorSlot slot = PcfOperatorSlot::Operator;
    QString elementName;
    QString rawFunctionName;
    QVector<DmxAttribute> attributes;

    const DmxAttribute* findAttribute(QStringView attrName) const
    {
        for (const auto& attr : attributes) {
            if (attr.name.compare(attrName, Qt::CaseInsensitive) == 0) {
                return &attr;
            }
        }
        return nullptr;
    }
};

struct PcfChildRef {
    QString childSystemName;
    float delay = 0.0f;
    bool endCap = false;
    bool disableChild = false;
};

struct PcfSystemDefinition {
    QString name;

    // Parsed convenience system-level attributes (Source 1 defaults)
    QString material;
    std::int32_t maxParticles = 1000;
    std::int32_t initialParticles = 0;
    DmxColor color{255, 255, 255, 255};
    float radius = 5.0f;
    float rotation = 0.0f;
    float rotationSpeed = 0.0f;
    std::int32_t sequenceNumber = 0;
    std::int32_t sequenceNumber1 = 0;
    DmxVec3 boundingBoxMin{-10.0f, -10.0f, -10.0f};
    DmxVec3 boundingBoxMax{10.0f, 10.0f, 10.0f};
    float cullRadius = 0.0f;
    float cullCost = 1.0f;
    std::int32_t cullControlPoint = 0;
    QString cullReplacementDefinition;
    std::int32_t fallbackMaxCount = -1;
    QString fallbackReplacementDefinition;
    QString lowViolenceDefinition;
    float timeToSleep = 0.0f;
    float maxDrawDistance = 100000.0f;
    bool sortParticles = true;
    bool viewModelEffect = false;
    bool screenSpaceEffect = false;
    std::int32_t minCpuLevel = 0;
    std::int32_t minGpuLevel = 0;
    bool batchParticleSystems = false;
    std::int32_t groupId = 0;
    float maxTimeStep = 0.1f;
    float minTimeStep = 0.0f;
    float simSpaceScale = 1.0f;
    bool preventNameBasedLookup = false;

    // Full raw system attributes retained for lossless downstream translation
    QVector<DmxAttribute> systemAttributes;

    // Six Source 1 operator slots
    QVector<PcfOperator> renderers;
    QVector<PcfOperator> operators;
    QVector<PcfOperator> initializers;
    QVector<PcfOperator> emitters;
    QVector<PcfOperator> forces;
    QVector<PcfOperator> constraints;

    // Child particle system references
    QVector<PcfChildRef> children;

    // Pre-collected, case-insensitively deduplicated asset dependencies
    QStringList referencedMaterials;
    QStringList referencedModels;
    QStringList referencedSystems;

    const DmxAttribute* findSystemAttribute(QStringView attrName) const
    {
        for (const auto& attr : systemAttributes) {
            if (attr.name.compare(attrName, Qt::CaseInsensitive) == 0) {
                return &attr;
            }
        }
        return nullptr;
    }
};

struct PcfDocument {
    QString sourceVirtualPath;
    int dmxEncodingVersion = 0;
    int pcfFormatVersion = 0;
    QVector<PcfSystemDefinition> systems;
    QStringList warnings;

    const PcfSystemDefinition* findSystem(QStringView systemName) const
    {
        for (const auto& sys : systems) {
            if (sys.name.compare(systemName, Qt::CaseInsensitive) == 0) {
                return &sys;
            }
        }
        return nullptr;
    }
};

} // namespace Domain::Particle
