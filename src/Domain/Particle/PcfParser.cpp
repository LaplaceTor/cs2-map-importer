#include "Domain/Particle/PcfParser.h"

#include <QCoreApplication>
#include <QSet>

#include <utility>

#include "Core/Error/ErrorCode.h"
#include "Domain/Particle/DmxBinaryReader.h"

namespace Domain::Particle {

namespace {

constexpr QStringView kParticleSystemType = u"DmeParticleSystemDefinition";

void appendUniqueCaseInsensitive(QStringList& target, QSet<QString>& seenLower, const QString& rawValue)
{
    const QString trimmed = rawValue.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    const QString key = trimmed.toLower();
    if (!seenLower.contains(key)) {
        seenLower.insert(key);
        target.push_back(trimmed);
    }
}

void parseOperatorSlot(
    const DmxDocument& dmx,
    const DmxElement& sysElem,
    QStringView slotAttrName,
    PcfOperatorSlot slot,
    QVector<PcfOperator>& outOps,
    QStringList& warnings,
    const QString& sysName)
{
    const DmxAttribute* slotAttr = sysElem.findAttribute(slotAttrName);
    if (!slotAttr) {
        return;
    }

    const auto* refs = slotAttr->asElementArray();
    if (!refs) {
        return;
    }

    outOps.reserve(refs->size());
    for (const DmxElementRef& ref : *refs) {
        if (ref.isNull()) {
            continue;
        }
        const DmxElement* opElem = dmx.elementAt(ref.index);
        if (!opElem) {
            warnings.push_back(QStringLiteral("System '%1': unresolved operator element ref %2 in '%3'")
                                   .arg(sysName)
                                   .arg(ref.index)
                                   .arg(slotAttrName.toString()));
            continue;
        }

        PcfOperator op;
        op.slot = slot;
        op.elementName = opElem->name;
        if (const DmxAttribute* fnAttr = opElem->findAttribute(u"functionName")) {
            if (const auto fn = fnAttr->asString()) {
                op.rawFunctionName = *fn;
            }
        }
        if (op.rawFunctionName.isEmpty()) {
            op.rawFunctionName = opElem->name;
        }
        op.attributes = opElem->attributes;
        outOps.push_back(std::move(op));
    }
}

void parseChildren(
    const DmxDocument& dmx,
    const DmxElement& sysElem,
    QVector<PcfChildRef>& outChildren,
    QStringList& warnings,
    const QString& sysName)
{
    const DmxAttribute* childrenAttr = sysElem.findAttribute(u"children");
    if (!childrenAttr) {
        return;
    }

    const auto* refs = childrenAttr->asElementArray();
    if (!refs) {
        return;
    }

    outChildren.reserve(refs->size());
    for (const DmxElementRef& ref : *refs) {
        if (ref.isNull()) {
            continue;
        }
        const DmxElement* childElem = dmx.elementAt(ref.index);
        if (!childElem) {
            warnings.push_back(QStringLiteral("System '%1': unresolved child element ref %2")
                                   .arg(sysName)
                                   .arg(ref.index));
            continue;
        }

        PcfChildRef childRef;

        if (childElem->type.compare(kParticleSystemType, Qt::CaseInsensitive) == 0) {
            childRef.childSystemName = childElem->name;
        } else {
            if (const DmxAttribute* targetAttr = childElem->findAttribute(u"child")) {
                if (const auto targetRef = targetAttr->asElementRef()) {
                    if (const DmxElement* targetElem = dmx.elementAt(targetRef->index)) {
                        childRef.childSystemName = targetElem->name;
                    }
                } else if (const auto targetName = targetAttr->asString()) {
                    childRef.childSystemName = *targetName;
                }
            }
            if (childRef.childSystemName.isEmpty()) {
                childRef.childSystemName = childElem->name;
            }

            if (const DmxAttribute* delayAttr = childElem->findAttribute(u"delay")) {
                childRef.delay = delayAttr->asFloat().value_or(0.0f);
            } else if (const DmxAttribute* mDelayAttr = childElem->findAttribute(u"m_flDelay")) {
                childRef.delay = mDelayAttr->asFloat().value_or(0.0f);
            }

            if (const DmxAttribute* endCapAttr = childElem->findAttribute(u"end cap")) {
                childRef.endCap = endCapAttr->asBool().value_or(false);
            } else if (const DmxAttribute* mEndCapAttr = childElem->findAttribute(u"m_bEndCap")) {
                childRef.endCap = mEndCapAttr->asBool().value_or(false);
            }

            if (const DmxAttribute* disableAttr = childElem->findAttribute(u"disable")) {
                childRef.disableChild = disableAttr->asBool().value_or(false);
            } else if (const DmxAttribute* disableChildAttr = childElem->findAttribute(u"disable child")) {
                childRef.disableChild = disableChildAttr->asBool().value_or(false);
            } else if (const DmxAttribute* mDisableAttr = childElem->findAttribute(u"m_bDisableChild")) {
                childRef.disableChild = mDisableAttr->asBool().value_or(false);
            }
        }

        if (!childRef.childSystemName.trimmed().isEmpty()) {
            outChildren.push_back(std::move(childRef));
        }
    }
}

void collectOperatorAssetRefs(
    const QVector<PcfOperator>& ops,
    QStringList& materials,
    QSet<QString>& seenMaterials,
    QStringList& models,
    QSet<QString>& seenModels)
{
    for (const PcfOperator& op : ops) {
        for (const DmxAttribute& attr : op.attributes) {
            if (attr.name.compare(u"material", Qt::CaseInsensitive) == 0) {
                if (const auto s = attr.asString()) {
                    appendUniqueCaseInsensitive(materials, seenMaterials, *s);
                }
            } else if (
                attr.name.compare(u"model", Qt::CaseInsensitive) == 0 ||
                attr.name.compare(u"model input", Qt::CaseInsensitive) == 0 ||
                attr.name.compare(u"model_input", Qt::CaseInsensitive) == 0 ||
                attr.name.compare(u"sequence 0 model", Qt::CaseInsensitive) == 0 ||
                attr.name.compare(u"sequence 1 model", Qt::CaseInsensitive) == 0 ||
                attr.name.compare(u"sequence 2 model", Qt::CaseInsensitive) == 0 ||
                attr.name.compare(u"sequence 3 model", Qt::CaseInsensitive) == 0) {
                if (const auto s = attr.asString()) {
                    appendUniqueCaseInsensitive(models, seenModels, *s);
                }
            }
        }
    }
}

PcfSystemDefinition parseSystemElement(
    const DmxDocument& dmx,
    const DmxElement& elem,
    QStringList& warnings)
{
    PcfSystemDefinition sys;
    sys.name = elem.name;
    sys.systemAttributes = elem.attributes;

    auto readStr = [&](QStringView key, QString& dst) {
        if (const DmxAttribute* attr = elem.findAttribute(key)) {
            if (const auto v = attr->asString()) {
                dst = *v;
            }
        }
    };
    auto readInt = [&](QStringView key, std::int32_t& dst) {
        if (const DmxAttribute* attr = elem.findAttribute(key)) {
            if (const auto v = attr->asInt()) {
                dst = *v;
            }
        }
    };
    auto readFloat = [&](QStringView key, float& dst) {
        if (const DmxAttribute* attr = elem.findAttribute(key)) {
            if (const auto v = attr->asFloat()) {
                dst = *v;
            }
        }
    };
    auto readBool = [&](QStringView key, bool& dst) {
        if (const DmxAttribute* attr = elem.findAttribute(key)) {
            if (const auto v = attr->asBool()) {
                dst = *v;
            }
        }
    };

    readStr(u"material", sys.material);
    readInt(u"max_particles", sys.maxParticles);
    readInt(u"initial_particles", sys.initialParticles);
    if (const DmxAttribute* colorAttr = elem.findAttribute(u"color")) {
        if (const auto c = colorAttr->asColor()) {
            sys.color = *c;
        }
    }
    readFloat(u"radius", sys.radius);
    readFloat(u"rotation", sys.rotation);
    readFloat(u"rotation_speed", sys.rotationSpeed);
    readInt(u"sequence_number", sys.sequenceNumber);
    readInt(u"sequence_number 1", sys.sequenceNumber1);
    if (const DmxAttribute* bbMinAttr = elem.findAttribute(u"bounding_box_min")) {
        if (const auto v = bbMinAttr->asVec3()) {
            sys.boundingBoxMin = *v;
        }
    }
    if (const DmxAttribute* bbMaxAttr = elem.findAttribute(u"bounding_box_max")) {
        if (const auto v = bbMaxAttr->asVec3()) {
            sys.boundingBoxMax = *v;
        }
    }
    readFloat(u"cull_radius", sys.cullRadius);
    readFloat(u"cull_cost", sys.cullCost);
    readInt(u"cull_control_point", sys.cullControlPoint);
    readStr(u"cull_replacement_definition", sys.cullReplacementDefinition);
    readInt(u"fallback_max_count", sys.fallbackMaxCount);
    readStr(u"fallback_replacement_definition", sys.fallbackReplacementDefinition);
    readStr(u"low_violence_definition", sys.lowViolenceDefinition);

    if (const DmxAttribute* sleepAttr = elem.findAttribute(u"time to sleep when not drawn")) {
        if (const auto v = sleepAttr->asFloat()) {
            sys.timeToSleep = *v;
        }
    } else {
        readFloat(u"time to sleep", sys.timeToSleep);
    }

    readFloat(u"maximum draw distance", sys.maxDrawDistance);
    readBool(u"Sort particles", sys.sortParticles);
    readBool(u"view model effect", sys.viewModelEffect);
    readBool(u"screen space effect", sys.screenSpaceEffect);
    readInt(u"minimum CPU level", sys.minCpuLevel);
    readInt(u"minimum GPU level", sys.minGpuLevel);
    readBool(u"batch particle systems", sys.batchParticleSystems);
    readInt(u"group id", sys.groupId);
    readFloat(u"maximum time step", sys.maxTimeStep);
    readFloat(u"minimum time step", sys.minTimeStep);
    readFloat(u"simulation space scale", sys.simSpaceScale);
    readBool(u"preventNameBasedLookup", sys.preventNameBasedLookup);

    parseOperatorSlot(dmx, elem, u"renderers", PcfOperatorSlot::Renderer, sys.renderers, warnings, sys.name);
    parseOperatorSlot(dmx, elem, u"operators", PcfOperatorSlot::Operator, sys.operators, warnings, sys.name);
    parseOperatorSlot(dmx, elem, u"initializers", PcfOperatorSlot::Initializer, sys.initializers, warnings, sys.name);
    parseOperatorSlot(dmx, elem, u"emitters", PcfOperatorSlot::Emitter, sys.emitters, warnings, sys.name);
    parseOperatorSlot(dmx, elem, u"forces", PcfOperatorSlot::Force, sys.forces, warnings, sys.name);
    parseOperatorSlot(dmx, elem, u"constraints", PcfOperatorSlot::Constraint, sys.constraints, warnings, sys.name);

    parseChildren(dmx, elem, sys.children, warnings, sys.name);

    // Pre-collect deduplicated asset references
    QSet<QString> seenMaterials;
    QSet<QString> seenModels;
    QSet<QString> seenSystems;

    appendUniqueCaseInsensitive(sys.referencedMaterials, seenMaterials, sys.material);
    collectOperatorAssetRefs(sys.renderers, sys.referencedMaterials, seenMaterials, sys.referencedModels, seenModels);
    collectOperatorAssetRefs(sys.operators, sys.referencedMaterials, seenMaterials, sys.referencedModels, seenModels);
    collectOperatorAssetRefs(sys.initializers, sys.referencedMaterials, seenMaterials, sys.referencedModels, seenModels);
    collectOperatorAssetRefs(sys.emitters, sys.referencedMaterials, seenMaterials, sys.referencedModels, seenModels);
    collectOperatorAssetRefs(sys.forces, sys.referencedMaterials, seenMaterials, sys.referencedModels, seenModels);
    collectOperatorAssetRefs(sys.constraints, sys.referencedMaterials, seenMaterials, sys.referencedModels, seenModels);

    for (const PcfChildRef& child : sys.children) {
        appendUniqueCaseInsensitive(sys.referencedSystems, seenSystems, child.childSystemName);
    }
    appendUniqueCaseInsensitive(sys.referencedSystems, seenSystems, sys.fallbackReplacementDefinition);
    appendUniqueCaseInsensitive(sys.referencedSystems, seenSystems, sys.lowViolenceDefinition);
    appendUniqueCaseInsensitive(sys.referencedSystems, seenSystems, sys.cullReplacementDefinition);

    return sys;
}

} // namespace

Core::Result<PcfDocument> PcfParser::parse(
    std::span<const std::byte> data,
    const QString& virtualPath)
{
    auto dmxResult = DmxBinaryReader::parse(data, virtualPath);
    if (!dmxResult.isSuccess()) {
        return Core::Result<PcfDocument>::failure(dmxResult.error(), dmxResult.message());
    }
    return parseDocument(dmxResult.value(), virtualPath);
}

Core::Result<PcfDocument> PcfParser::parseDocument(
    const DmxDocument& dmx,
    const QString& virtualPath)
{
    if (dmx.formatName.compare(QLatin1String("pcf"), Qt::CaseInsensitive) != 0) {
        return Core::Result<PcfDocument>::failure(
            Core::Error::ErrorCode::InvalidFile,
            QCoreApplication::translate("PcfParser", "DMX document format is '%1', expected 'pcf'")
                .arg(dmx.formatName),
            virtualPath);
    }

    PcfDocument doc;
    doc.sourceVirtualPath = virtualPath;
    doc.dmxEncodingVersion = dmx.encodingVersion;
    doc.pcfFormatVersion = dmx.formatVersion;

    QSet<std::int32_t> visitedIndices;

    // 1. Walk root particleSystemDefinitions array in authored order
    if (const DmxElement* root = dmx.rootElement()) {
        if (const DmxAttribute* defsAttr = root->findAttribute(u"particleSystemDefinitions")) {
            if (const auto* refs = defsAttr->asElementArray()) {
                for (const DmxElementRef& ref : *refs) {
                    if (!ref.isValidIndex() || visitedIndices.contains(ref.index)) {
                        continue;
                    }
                    const DmxElement* elem = dmx.elementAt(ref.index);
                    if (!elem) {
                        doc.warnings.push_back(
                            QStringLiteral("Unresolved particleSystemDefinitions element index %1").arg(ref.index));
                        continue;
                    }
                    if (elem->type.compare(kParticleSystemType, Qt::CaseInsensitive) != 0) {
                        continue;
                    }
                    visitedIndices.insert(ref.index);
                    doc.systems.push_back(parseSystemElement(dmx, *elem, doc.warnings));
                }
            }
        }
    }

    // 2. Fallback scan for any DmeParticleSystemDefinition not referenced by the root array
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(dmx.elements.size()); ++i) {
        if (visitedIndices.contains(i)) {
            continue;
        }
        const DmxElement& elem = dmx.elements[i];
        if (elem.type.compare(kParticleSystemType, Qt::CaseInsensitive) == 0) {
            visitedIndices.insert(i);
            doc.systems.push_back(parseSystemElement(dmx, elem, doc.warnings));
        }
    }

    return Core::Result<PcfDocument>::success(std::move(doc));
}

} // namespace Domain::Particle
