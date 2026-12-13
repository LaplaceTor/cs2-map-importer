#include "Domain/Particle/ParticleTranslator.h"
#include "Domain/Particle/ParticleOperatorCatalog.h"

#include "Core/Error/ErrorCode.h"

#include <QCoreApplication>

#include <algorithm>
#include <cmath>

namespace Domain::Particle {

namespace {

using Core::Error::ErrorCode;

ParticleSourceSlot toSourceSlot(PcfOperatorSlot slot) noexcept
{
    switch (slot) {
    case PcfOperatorSlot::Renderer:
        return ParticleSourceSlot::Renderer;
    case PcfOperatorSlot::Operator:
        return ParticleSourceSlot::Operator;
    case PcfOperatorSlot::Initializer:
        return ParticleSourceSlot::Initializer;
    case PcfOperatorSlot::Emitter:
        return ParticleSourceSlot::Emitter;
    case PcfOperatorSlot::Force:
        return ParticleSourceSlot::Force;
    case PcfOperatorSlot::Constraint:
        return ParticleSourceSlot::Constraint;
    }
    return ParticleSourceSlot::Operator;
}

Kv3Object makeFloatLiteral(double value)
{
    Kv3Object obj;
    obj.set(QStringLiteral("m_nType"), QStringLiteral("PF_TYPE_LITERAL"));
    obj.set(QStringLiteral("m_flLiteralValue"), value);
    return obj;
}

Kv3Object makeVecLiteral(const DmxVec3& v)
{
    Kv3Object obj;
    obj.set(QStringLiteral("m_nType"), QStringLiteral("PVEC_TYPE_LITERAL"));
    obj.set(QStringLiteral("m_vLiteralValue"), Kv3Array::fromVec3(v.x, v.y, v.z));
    return obj;
}

Kv3Object makeTransformFromCp(int cpIndex)
{
    Kv3Object obj;
    obj.set(QStringLiteral("m_nType"), QStringLiteral("PT_TYPE_CONTROL_POINT"));
    obj.set(QStringLiteral("m_nControlPoint"), cpIndex);
    return obj;
}

QString normalizeMaterialLookupKey(QStringView rawMaterial)
{
    QString key = rawMaterial.trimmed().toString().replace(QLatin1Char('\\'), QLatin1Char('/')).toLower();
    while (key.startsWith(QLatin1Char('/'))) {
        key.remove(0, 1);
    }
    if (key.startsWith(QStringLiteral("materials/"))) {
        key.remove(0, 10);
    }
    if (key.endsWith(QStringLiteral(".vmt"))) {
        key.chop(4);
    }
    return key;
}

const ResolvedParticleMaterial* findResolvedMaterial(
    const QHash<QString, ResolvedParticleMaterial>* map,
    const QString& rawMaterial)
{
    if (!map || rawMaterial.trimmed().isEmpty()) {
        return nullptr;
    }
    const QString exactLower = rawMaterial.trimmed().replace(QLatin1Char('\\'), QLatin1Char('/')).toLower();
    if (const auto it = map->constFind(exactLower); it != map->constEnd()) {
        return &it.value();
    }
    const QString normKey = normalizeMaterialLookupKey(rawMaterial);
    if (const auto it = map->constFind(normKey); it != map->constEnd()) {
        return &it.value();
    }
    const QString withPrefix = QStringLiteral("materials/") + normKey + QStringLiteral(".vmt");
    if (const auto it = map->constFind(withPrefix); it != map->constEnd()) {
        return &it.value();
    }
    return nullptr;
}

QString resolveSystemVpcfPath(const QHash<QString, QString>* systemMap, const QString& sysName)
{
    if (!systemMap || sysName.trimmed().isEmpty()) {
        return {};
    }
    const QString key = sysName.trimmed().toLower();
    if (const auto it = systemMap->constFind(key); it != systemMap->constEnd()) {
        return it.value();
    }
    return {};
}

QString cpAxisToString(int axis)
{
    switch (axis) {
    case 1:
        return QStringLiteral("PARTICLE_CP_AXIS_Y");
    case 2:
        return QStringLiteral("PARTICLE_CP_AXIS_Z");
    case 3:
        return QStringLiteral("PARTICLE_CP_AXIS_NEGATIVE_X");
    case 4:
        return QStringLiteral("PARTICLE_CP_AXIS_NEGATIVE_Y");
    case 5:
        return QStringLiteral("PARTICLE_CP_AXIS_NEGATIVE_Z");
    case 0:
    default:
        return QStringLiteral("PARTICLE_CP_AXIS_X");
    }
}

bool dmxAttrToKv3(const DmxAttribute& attr, FieldValueKind kind, Kv3Value& outValue)
{
    switch (kind) {
    case FieldValueKind::Skip:
        return false;
    case FieldValueKind::FloatInput:
        if (const auto d = attr.asDouble()) {
            outValue = makeFloatLiteral(*d);
            return true;
        }
        return false;
    case FieldValueKind::VecInput:
        if (const auto v = attr.asVec3()) {
            outValue = makeVecLiteral(*v);
            return true;
        }
        return false;
    case FieldValueKind::ColorRgb:
        if (const auto c = attr.asColor()) {
            outValue = Kv3Array::fromColor3(c->r, c->g, c->b);
            return true;
        }
        return false;
    case FieldValueKind::ColorRgba:
        if (const auto c = attr.asColor()) {
            outValue = Kv3Array::fromColor4(c->r, c->g, c->b, c->a);
            return true;
        }
        return false;
    case FieldValueKind::ParticleAttrField:
        if (const auto i = attr.asInt()) {
            outValue = static_cast<std::int64_t>(*i);
            return true;
        }
        return false;
    case FieldValueKind::TransformFromCp:
        if (const auto i = attr.asInt()) {
            outValue = makeTransformFromCp(*i);
            return true;
        }
        return false;
    case FieldValueKind::EndCapMode:
        if (const auto i = attr.asInt()) {
            outValue = ParticleOperatorCatalog::endCapModeToString(*i);
            return true;
        }
        return false;
    case FieldValueKind::SetMethod:
        if (const auto i = attr.asInt()) {
            outValue = ParticleOperatorCatalog::setMethodToString(*i);
            return true;
        }
        return false;
    case FieldValueKind::CollisionMode:
        if (const auto i = attr.asInt()) {
            outValue = ParticleOperatorCatalog::collisionModeToString(*i);
            return true;
        }
        return false;
    case FieldValueKind::TraceSet:
        if (const auto i = attr.asInt()) {
            outValue = ParticleOperatorCatalog::traceSetToString(*i);
            return true;
        }
        return false;
    case FieldValueKind::OrientationType:
        if (const auto i = attr.asInt()) {
            outValue = ParticleOperatorCatalog::orientationTypeToString(*i);
            return true;
        }
        return false;
    case FieldValueKind::ColorBlendMode:
        if (const auto i = attr.asInt()) {
            outValue = ParticleOperatorCatalog::colorBlendModeToString(*i);
            return true;
        }
        return false;
    case FieldValueKind::IntToBool:
        if (const auto b = attr.asBool()) {
            outValue = *b;
            return true;
        }
        return false;
    case FieldValueKind::BoolToInt:
        if (const auto i = attr.asInt()) {
            outValue = static_cast<std::int64_t>(*i);
            return true;
        }
        return false;
    case FieldValueKind::PathParamField:
    case FieldValueKind::Auto:
    default:
        break;
    }

    if (const auto b = std::get_if<bool>(&attr.value)) {
        outValue = *b;
        return true;
    }
    if (const auto i = std::get_if<std::int32_t>(&attr.value)) {
        outValue = static_cast<std::int64_t>(*i);
        return true;
    }
    if (const auto f = std::get_if<float>(&attr.value)) {
        outValue = static_cast<double>(*f);
        return true;
    }
    if (const auto d = std::get_if<double>(&attr.value)) {
        outValue = *d;
        return true;
    }
    if (const auto s = std::get_if<QString>(&attr.value)) {
        outValue = *s;
        return true;
    }
    if (const auto c = std::get_if<DmxColor>(&attr.value)) {
        outValue = Kv3Array::fromColor4(c->r, c->g, c->b, c->a);
        return true;
    }
    if (const auto v3 = std::get_if<DmxVec3>(&attr.value)) {
        outValue = Kv3Array::fromVec3(v3->x, v3->y, v3->z);
        return true;
    }
    if (const auto v2 = std::get_if<DmxVec2>(&attr.value)) {
        Kv3Array arr;
        arr.reserve(2);
        arr.append(static_cast<double>(v2->x));
        arr.append(static_cast<double>(v2->y));
        outValue = std::move(arr);
        return true;
    }
    if (const auto v4 = std::get_if<DmxVec4>(&attr.value)) {
        Kv3Array arr;
        arr.reserve(4);
        arr.append(static_cast<double>(v4->x));
        arr.append(static_cast<double>(v4->y));
        arr.append(static_cast<double>(v4->z));
        arr.append(static_cast<double>(v4->w));
        outValue = std::move(arr);
        return true;
    }
    return false;
}

double attrDouble(const PcfOperator& op, QStringView name, double fallback)
{
    if (const auto* attr = op.findAttribute(name)) {
        if (const auto d = attr->asDouble()) {
            return *d;
        }
    }
    return fallback;
}

int attrInt(const PcfOperator& op, QStringView name, int fallback)
{
    if (const auto* attr = op.findAttribute(name)) {
        if (const auto i = attr->asInt()) {
            return *i;
        }
    }
    return fallback;
}

bool attrBool(const PcfOperator& op, QStringView name, bool fallback)
{
    if (const auto* attr = op.findAttribute(name)) {
        if (const auto b = attr->asBool()) {
            return *b;
        }
    }
    return fallback;
}

QString attrString(const PcfOperator& op, QStringView name, const QString& fallback = {})
{
    if (const auto* attr = op.findAttribute(name)) {
        if (const auto s = attr->asString()) {
            return *s;
        }
    }
    return fallback;
}

void applyCommonFunctionAttributes(const PcfOperator& op, Kv3Object& outObj)
{
    bool hasStrengthRandMin = false;
    bool hasStrengthRandMax = false;
    double strengthMin = 1.0;
    double strengthMax = 1.0;
    int strengthSeed = -1;

    for (const auto& attr : op.attributes) {
        const QString lower = attr.name.toLower();
        if (lower == QLatin1String("operator strength random scale min")) {
            if (const auto d = attr.asDouble()) {
                hasStrengthRandMin = true;
                strengthMin = *d;
            }
            continue;
        }
        if (lower == QLatin1String("operator strength random scale max")
            || lower == QLatin1String("operator time strength random scale max")) {
            if (const auto d = attr.asDouble()) {
                hasStrengthRandMax = true;
                strengthMax = *d;
            }
            continue;
        }
        if (lower == QLatin1String("operator strength scale seed")) {
            if (const auto i = attr.asInt()) {
                strengthSeed = *i;
            }
            continue;
        }

        if (const FieldMapping* common = ParticleOperatorCatalog::findCommonFunctionField(lower)) {
            Kv3Value val;
            if (dmxAttrToKv3(attr, common->kind, val)) {
                outObj.set(common->cs2FieldName, std::move(val));
            }
        }
    }

    if ((hasStrengthRandMin || hasStrengthRandMax) && !outObj.contains(QStringLiteral("m_flOpStrength"))) {
        Kv3Object strength;
        strength.set(QStringLiteral("m_nType"), QStringLiteral("PF_TYPE_RANDOM_UNIFORM"));
        strength.set(QStringLiteral("m_flRandomMin"), strengthMin);
        strength.set(QStringLiteral("m_flRandomMax"), strengthMax);
        strength.set(QStringLiteral("m_nRandomMode"), QStringLiteral("PF_RANDOM_MODE_CONSTANT"));
        if (strengthSeed >= 0) {
            strength.set(QStringLiteral("m_nRandomSeed"), strengthSeed);
        }
        outObj.set(QStringLiteral("m_flOpStrength"), std::move(strength));
    }
}

void applyMappedFields(const PcfOperator& op, const OperatorDescriptor& desc, Kv3Object& outObj)
{
    for (const auto& attr : op.attributes) {
        const QString lower = attr.name.toLower();
        for (const auto& mapping : desc.fields) {
            if (mapping.s1AttrLower == lower) {
                if (mapping.kind == FieldValueKind::Skip || mapping.cs2FieldName.isEmpty()) {
                    break;
                }
                Kv3Value val;
                if (dmxAttrToKv3(attr, mapping.kind, val)) {
                    outObj.set(mapping.cs2FieldName, std::move(val));
                }
                break;
            }
        }
    }
}

void populatePathParams(const PcfOperator& op, Kv3Object& outObj, const QString& fieldName = QStringLiteral("m_PathParams"))
{
    Kv3Object pathParams;
    if (const auto* a = op.findAttribute(u"start control point number")) {
        if (const auto i = a->asInt()) {
            pathParams.set(QStringLiteral("m_nStartControlPointNumber"), *i);
        }
    }
    if (const auto* a = op.findAttribute(u"mid control point number")) {
        if (const auto i = a->asInt()) {
            pathParams.set(QStringLiteral("m_nMidControlPointNumber"), *i);
        }
    }
    if (const auto* a = op.findAttribute(u"end control point number")) {
        if (const auto i = a->asInt()) {
            pathParams.set(QStringLiteral("m_nEndControlPointNumber"), *i);
        }
    }
    if (const auto* a = op.findAttribute(u"bulge control 0=random 1=orientation of start pnt 2=orientation of end point")) {
        if (const auto i = a->asInt()) {
            pathParams.set(QStringLiteral("m_nBulgeControl"), *i);
        }
    }
    if (const auto* a = op.findAttribute(u"bulge")) {
        if (const auto d = a->asDouble()) {
            pathParams.set(QStringLiteral("m_flBulge"), *d);
        }
    } else if (const auto* a2 = op.findAttribute(u"random bulge")) {
        if (const auto d = a2->asDouble()) {
            pathParams.set(QStringLiteral("m_flBulge"), *d);
        }
    }
    if (const auto* a = op.findAttribute(u"mid point position")) {
        if (const auto d = a->asDouble()) {
            pathParams.set(QStringLiteral("m_flMidPoint"), *d);
        }
    }
    if (!pathParams.isEmpty()) {
        outObj.set(fieldName, std::move(pathParams));
    }
}

void applySetMethodFromS1Flags(const PcfOperator& op, Kv3Object& outObj)
{
    if (attrBool(op, u"output is scalar of initial random range", false)) {
        outObj.set(QStringLiteral("m_nSetMethod"), QStringLiteral("PARTICLE_SET_SCALE_INITIAL_VALUE"));
    } else if (attrBool(op, u"output is scalar of current value", false)) {
        outObj.set(QStringLiteral("m_nSetMethod"), QStringLiteral("PARTICLE_SET_SCALE_CURRENT_VALUE"));
    } else if (const auto* sm = op.findAttribute(u"set value method")) {
        if (const auto i = sm->asInt()) {
            outObj.set(QStringLiteral("m_nSetMethod"), ParticleOperatorCatalog::setMethodToString(*i));
        }
    }
}

Kv3Object buildRandomFloatInput(double minVal, double maxVal, double exponent, bool randomSignFlip)
{
    Kv3Object input;
    const bool isConstant = std::abs(maxVal - minVal) <= 1e-6;
    if (isConstant && !randomSignFlip) {
        input.set(QStringLiteral("m_nType"), QStringLiteral("PF_TYPE_LITERAL"));
        input.set(QStringLiteral("m_flLiteralValue"), minVal);
        return input;
    }

    const bool isBiased = !isConstant && std::abs(exponent - 1.0) > 1e-4 && exponent > 1e-4;
    if (isBiased) {
        input.set(QStringLiteral("m_nType"), QStringLiteral("PF_TYPE_RANDOM_BIASED"));
        input.set(QStringLiteral("m_flRandomMin"), minVal);
        input.set(QStringLiteral("m_flRandomMax"), maxVal);
        input.set(QStringLiteral("m_nBiasType"), QStringLiteral("PF_BIAS_TYPE_EXPONENTIAL"));
        input.set(QStringLiteral("m_flBiasParameter"), 1.0 / exponent);
        input.set(QStringLiteral("m_nRandomMode"), QStringLiteral("PF_RANDOM_MODE_CONSTANT"));
    } else {
        input.set(QStringLiteral("m_nType"), QStringLiteral("PF_TYPE_RANDOM_UNIFORM"));
        input.set(QStringLiteral("m_flRandomMin"), minVal);
        input.set(QStringLiteral("m_flRandomMax"), maxVal);
        input.set(QStringLiteral("m_nRandomMode"), QStringLiteral("PF_RANDOM_MODE_CONSTANT"));
    }
    if (randomSignFlip) {
        input.set(QStringLiteral("m_bHasRandomSignFlip"), true);
    }
    return input;
}

void translateInitFloatRandom(const PcfOperator& op, const OperatorDescriptor& desc, Kv3Object& outObj)
{
    const QString canonLower = desc.canonicalName.toLower();
    int outputField = desc.defaultOutputField;
    double minVal = 0.0;
    double maxVal = 0.0;
    double exponent = 1.0;
    bool randomSignFlip = false;

    if (canonLower == QLatin1String("lifetime random")) {
        minVal = attrDouble(op, u"lifetime_min", 1.0);
        maxVal = attrDouble(op, u"lifetime_max", minVal);
        exponent = attrDouble(op, u"lifetime_random_exponent", 1.0);
    } else if (canonLower == QLatin1String("alpha random")) {
        const double rawMin = attrDouble(op, u"alpha_min", 255.0);
        const double rawMax = attrDouble(op, u"alpha_max", 255.0);
        minVal = std::clamp(rawMin / 255.0, 0.0, 1.0);
        maxVal = std::clamp(rawMax / 255.0, 0.0, 1.0);
        exponent = attrDouble(op, u"alpha_random_exponent", 1.0);
    } else if (canonLower == QLatin1String("radius random")) {
        minVal = attrDouble(op, u"radius_min", 1.0);
        maxVal = attrDouble(op, u"radius_max", minVal);
        exponent = attrDouble(op, u"radius_random_exponent", 1.0);
    } else if (canonLower == QLatin1String("rotation random")) {
        const double initial = attrDouble(op, u"rotation_initial", 0.0);
        const double offMin = attrDouble(op, u"rotation_offset_min", 0.0);
        const double offMax = attrDouble(op, u"rotation_offset_max", 360.0);
        minVal = initial + offMin;
        maxVal = initial + offMax;
        exponent = attrDouble(op, u"rotation_random_exponent", 1.0);
        randomSignFlip = attrBool(op, u"randomly_flip_direction", false);
    } else if (canonLower == QLatin1String("rotation speed random")) {
        const double base = attrDouble(op, u"rotation_speed_constant", 0.0);
        const double rMin = attrDouble(op, u"rotation_speed_random_min", 0.0);
        const double rMax = attrDouble(op, u"rotation_speed_random_max", 0.0);
        minVal = base + rMin;
        maxVal = base + rMax;
        exponent = attrDouble(op, u"rotation_speed_random_exponent", 1.0);
        randomSignFlip = attrBool(op, u"randomly_flip_direction", false);
    } else if (canonLower == QLatin1String("rotation yaw random")) {
        const double initial = attrDouble(op, u"yaw_initial", 0.0);
        const double offMin = attrDouble(op, u"yaw_offset_min", 0.0);
        const double offMax = attrDouble(op, u"yaw_offset_max", 360.0);
        minVal = initial + offMin;
        maxVal = initial + offMax;
        exponent = attrDouble(op, u"yaw_random_exponent", 1.0);
        randomSignFlip = attrBool(op, u"randomly_flip_direction", false);
    } else if (canonLower == QLatin1String("trail length random")) {
        minVal = attrDouble(op, u"length_min", 0.1);
        maxVal = attrDouble(op, u"length_max", minVal);
        exponent = attrDouble(op, u"length_random_exponent", 1.0);
    } else {
        // Scalar Random
        outputField = attrInt(op, u"output field", desc.defaultOutputField);
        minVal = attrDouble(op, u"min", 0.0);
        maxVal = attrDouble(op, u"max", minVal);
        exponent = attrDouble(op, u"random_exponent", 1.0);
    }

    outObj.set(QStringLiteral("m_InputValue"), buildRandomFloatInput(minVal, maxVal, exponent, randomSignFlip));
    outObj.set(QStringLiteral("m_nOutputField"), outputField);
}

void translateInitFloatRemapScalar(const PcfOperator& op, Kv3Object& outObj)
{
    const int inputField = attrInt(op, u"input field", static_cast<int>(ParticleAttributeId::CreationTime));
    const int outputField = attrInt(op, u"output field", static_cast<int>(ParticleAttributeId::Radius));
    const double inMin = attrDouble(op, u"input minimum", 0.0);
    const double inMax = attrDouble(op, u"input maximum", 1.0);
    const double outMin = attrDouble(op, u"output minimum", 0.0);
    const double outMax = attrDouble(op, u"output maximum", 1.0);

    Kv3Object inputVal;
    if (inputField == static_cast<int>(ParticleAttributeId::CreationTime)) {
        inputVal.set(QStringLiteral("m_nType"), QStringLiteral("PF_TYPE_COLLECTION_AGE"));
    } else {
        inputVal.set(QStringLiteral("m_nType"), QStringLiteral("PF_TYPE_PARTICLE_FLOAT"));
        inputVal.set(QStringLiteral("m_nScalarAttribute"), inputField);
    }
    inputVal.set(QStringLiteral("m_nMapType"), QStringLiteral("PF_MAP_TYPE_REMAP"));
    inputVal.set(QStringLiteral("m_flInput0"), inMin);
    inputVal.set(QStringLiteral("m_flInput1"), inMax);
    inputVal.set(QStringLiteral("m_flOutput0"), outMin);
    inputVal.set(QStringLiteral("m_flOutput1"), outMax);

    outObj.set(QStringLiteral("m_InputValue"), std::move(inputVal));
    outObj.set(QStringLiteral("m_nOutputField"), outputField);
    applySetMethodFromS1Flags(op, outObj);
}

void translateInitFloatRemapCpToScalar(const PcfOperator& op, Kv3Object& outObj)
{
    const int cpNum = attrInt(op, u"input control point number", 0);
    const int cpField = attrInt(op, u"input field 0-2 x/y/z", 0);
    const int outputField = attrInt(op, u"output field", static_cast<int>(ParticleAttributeId::Radius));
    const double inMin = attrDouble(op, u"input minimum", 0.0);
    const double inMax = attrDouble(op, u"input maximum", 1.0);
    const double outMin = attrDouble(op, u"output minimum", 0.0);
    const double outMax = attrDouble(op, u"output maximum", 1.0);

    Kv3Object inputVal;
    inputVal.set(QStringLiteral("m_nType"), QStringLiteral("PF_TYPE_CONTROL_POINT_COMPONENT"));
    inputVal.set(QStringLiteral("m_nControlPoint"), cpNum);
    inputVal.set(QStringLiteral("m_nVectorComponent"), cpField);
    inputVal.set(QStringLiteral("m_nMapType"), QStringLiteral("PF_MAP_TYPE_REMAP"));
    inputVal.set(QStringLiteral("m_flInput0"), inMin);
    inputVal.set(QStringLiteral("m_flInput1"), inMax);
    inputVal.set(QStringLiteral("m_flOutput0"), outMin);
    inputVal.set(QStringLiteral("m_flOutput1"), outMax);

    outObj.set(QStringLiteral("m_InputValue"), std::move(inputVal));
    outObj.set(QStringLiteral("m_nOutputField"), outputField);
    applySetMethodFromS1Flags(op, outObj);
}

void applyVisibilityInputs(const PcfOperator& op,
                           bool isTrailOrRope,
                           const QString& systemName,
                           Kv3Object& rendererObj,
                           ParticleTranslateResult& result)
{
    bool hasAnyVis = false;
    int cpIn = -1;
    double proxyRadius = 0.0;
    double radiusScaleMin = 1.0;
    double alphaScaleMin = 1.0;

    Kv3Object vis;
    auto readVisInt = [&](QStringView s1Name, const char* cs2Name, int* capture = nullptr) {
        if (const auto* a = op.findAttribute(s1Name)) {
            if (const auto i = a->asInt()) {
                hasAnyVis = true;
                vis.set(QString::fromLatin1(cs2Name), *i);
                if (capture) {
                    *capture = *i;
                }
            }
        }
    };
    auto readVisFloat = [&](QStringView s1Name, const char* cs2Name, double* capture = nullptr) {
        if (const auto* a = op.findAttribute(s1Name)) {
            if (const auto d = a->asDouble()) {
                hasAnyVis = true;
                vis.set(QString::fromLatin1(cs2Name), *d);
                if (capture) {
                    *capture = *d;
                }
            }
        }
    };

    readVisInt(u"visibility input control point", "m_nCPin", &cpIn);
    readVisInt(u"visibility proxy input control point number", "m_nCPin", &cpIn);
    readVisFloat(u"visibility proxy radius", "m_flProxyRadius", &proxyRadius);
    readVisFloat(u"visibility input minimum", "m_flInputMin");
    readVisFloat(u"visibility proxy input minimum", "m_flInputMin");
    readVisFloat(u"visibility input maximum", "m_flInputMax");
    readVisFloat(u"visibility proxy input maximum", "m_flInputMax");
    readVisFloat(u"visibility alpha scale minimum", "m_flAlphaScaleMin", &alphaScaleMin);
    readVisFloat(u"visibility alpha scale maximum", "m_flAlphaScaleMax");
    readVisFloat(u"visibility radius scale minimum", "m_flRadiusScaleMin", &radiusScaleMin);
    readVisFloat(u"visibility radius scale maximum", "m_flRadiusScaleMax");
    readVisFloat(u"visibility camera depth bias", "m_flCameraBias");
    readVisFloat(u"visibility input distance minimum", "m_flDistanceInputMin");
    readVisFloat(u"visibility input distance maximum", "m_flDistanceInputMax");
    readVisFloat(u"visibility input dot minimum", "m_flDotInputMin");
    readVisFloat(u"visibility input dot maximum", "m_flDotInputMax");

    if (!hasAnyVis) {
        return;
    }

    // Compensation #2: Trails/Ropes legacy VisibilityInputs sanitization.
    // In bv>=11, VisibilityInputs becomes active on Trails/Ropes; legacy S1 sparks/trails
    // often carry m_nCPin < 0 + m_flProxyRadius > 0 + m_flRadiusScaleMin == 0 (or alphaScaleMin == 0),
    // which collapses trail radius/alpha to zero when occluded!
    if (isTrailOrRope && cpIn < 0 && proxyRadius > 0.0
        && (std::abs(radiusScaleMin) <= 1e-6 || std::abs(alphaScaleMin) <= 1e-6)) {
        result.compensatedIssues++;
        result.warnings.append(QCoreApplication::translate(
            "ParticleTranslator",
            "[%1] Stripped legacy VisibilityInputs (m_nCPin=%2, proxyRadius=%3) on trail/rope renderer to prevent bv=12 occlusion invisibility.")
                                   .arg(systemName)
                                   .arg(cpIn)
                                   .arg(proxyRadius));
        return;
    }

    rendererObj.set(QStringLiteral("VisibilityInputs"), std::move(vis));
}

void applyVmtAndRendererCommon(const PcfSystemDefinition& system,
                               const PcfOperator& op,
                               const ParticleTranslatePolicy& policy,
                               const ResolvedParticleMaterial* resolvedMat,
                               bool isSprites,
                               bool isTrails,
                               bool isRopes,
                               Kv3Object& rendererObj,
                               ParticleTranslateResult& result)
{
    // Migrate deprecated CParticleSystemDefinition::Sort particles -> CBaseRendererSource2::m_nSortMethod
    if (system.sortParticles) {
        rendererObj.set(QStringLiteral("m_nSortMethod"), QStringLiteral("PARTICLE_SORTING_NEAREST"));
    }

    // Policy: Disable Diffuse Lighting
    if (policy.disableDiffuse) {
        rendererObj.set(QStringLiteral("m_flDiffuseAmount"), 0.0);
        rendererObj.set(QStringLiteral("m_flSelfIllumAmount"), 1.0);
    }

    // Build m_vecTexturesInput
    QString vtexPath;
    QString vtex2Path;
    if (resolvedMat && !resolvedMat->resolvedVtexRelPath.isEmpty()) {
        vtexPath = resolvedMat->resolvedVtexRelPath;
        vtex2Path = resolvedMat->resolvedVtex2RelPath;
    }

    const Domain::Material::VmtMaterial* vmt = (resolvedMat && resolvedMat->parsedVmt.has_value())
        ? &(*resolvedMat->parsedVmt)
        : nullptr;
    const QString shaderLower = resolvedMat ? resolvedMat->shaderLower : QString{};

    // Compensation #4: Never disable renderer on $splinetype mismatch; warn only!
    if (vmt && vmt->hasParam(QStringLiteral("$splinetype"))) {
        const int splineType = vmt->intParam(QStringLiteral("$splinetype"), 0);
        if (isSprites && splineType != 0) {
            result.compensatedIssues++;
            result.warnings.append(QCoreApplication::translate(
                "ParticleTranslator",
                "[%1] Material '%2' has $splinetype=%3 on sprite renderer; kept renderer enabled (warn only).")
                                       .arg(system.name, resolvedMat->sourceVmtRelPath)
                                       .arg(splineType));
        } else if ((isTrails || isRopes) && splineType == 0) {
            result.compensatedIssues++;
            result.warnings.append(QCoreApplication::translate(
                "ParticleTranslator",
                "[%1] Material '%2' has $splinetype=0 on trail/rope renderer; kept renderer enabled (warn only).")
                                       .arg(system.name, resolvedMat->sourceVmtRelPath));
        }
    }

    if (vmt) {
        // Blend modes
        if (vmt->boolParam(QStringLiteral("$additive"), false)) {
            rendererObj.set(QStringLiteral("m_nOutputBlendMode"), QStringLiteral("PARTICLE_OUTPUT_BLEND_MODE_ADD"));
        } else if (vmt->boolParam(QStringLiteral("$addoverblend"), false)) {
            rendererObj.set(QStringLiteral("m_nOutputBlendMode"), QStringLiteral("PARTICLE_OUTPUT_BLEND_MODE_BLEND_ADD"));
        } else if (vmt->boolParam(QStringLiteral("$mod2x"), false)
                   || shaderLower == QLatin1String("decalmodulate")) {
            rendererObj.set(QStringLiteral("m_nOutputBlendMode"), QStringLiteral("PARTICLE_OUTPUT_BLEND_MODE_MOD2X"));
        }

        if (vmt->hasParam(QStringLiteral("$addself"))) {
            const float addSelf = vmt->floatParam(QStringLiteral("$addself"), 0.0f);
            if (addSelf > 0.0f) {
                rendererObj.set(QStringLiteral("m_flAddSelfAmount"), static_cast<double>(addSelf));
            }
        }

        if (vmt->hasParam(QStringLiteral("$overbrightfactor"))) {
            const float obf = vmt->floatParam(QStringLiteral("$overbrightfactor"), 1.0f);
            if (std::abs(obf - 1.0f) > 1e-4f) {
                rendererObj.set(QStringLiteral("m_flOverbrightFactor"), static_cast<double>(obf));
            }
        }

        // Fog ($nofog / $vertexfogamount)
        const bool noFog = vmt->boolParam(QStringLiteral("$nofog"), false);
        const bool hasVertexFog = vmt->hasParam(QStringLiteral("$vertexfogamount"));
        const float vertexFogAmt = hasVertexFog ? vmt->floatParam(QStringLiteral("$vertexfogamount"), 1.0f) : 1.0f;
        if (noFog || (hasVertexFog && vertexFogAmt <= 0.0f)) {
            rendererObj.set(QStringLiteral("m_nFogType"), QStringLiteral("PARTICLE_FOG_DISABLED"));
        } else if (hasVertexFog && vertexFogAmt < 1.0f) {
            rendererObj.set(QStringLiteral("m_flFogAmount"), static_cast<double>(vertexFogAmt));
        }

        // Depth feathering ($depthblend / $depthblendscale), gated by policy.allowDepthBlend
        if (policy.allowDepthBlend && vmt->boolParam(QStringLiteral("$depthblend"), false)) {
            rendererObj.set(QStringLiteral("m_nFeatheringMode"),
                            QStringLiteral("PARTICLE_DEPTH_FEATHERING_ON_OPTIONAL"));
            double featherDist = 16.0;
            if (vmt->hasParam(QStringLiteral("$depthblendscale"))) {
                const float scale = vmt->floatParam(QStringLiteral("$depthblendscale"), 16.0f);
                if (scale > 0.0f) {
                    featherDist = std::clamp(static_cast<double>(scale), 1.0, 512.0);
                }
            }
            rendererObj.set(QStringLiteral("m_flFeatheringMaxDist"), featherDist);
        }

        if (vmt->boolParam(QStringLiteral("$ignorez"), false)) {
            rendererObj.set(QStringLiteral("m_bDisableZBuffering"), true);
        }
        if (isRopes && vmt->boolParam(QStringLiteral("$opaque"), false)) {
            rendererObj.set(QStringLiteral("m_bDrawAsOpaque"), true);
        }

        if (vmt->hasParam(QStringLiteral("$orientation")) && !rendererObj.contains(QStringLiteral("m_nOrientationType"))) {
            const int orient = vmt->intParam(QStringLiteral("$orientation"), 0);
            rendererObj.set(QStringLiteral("m_nOrientationType"),
                            ParticleOperatorCatalog::orientationTypeToString(orient));
        }

        if (vmt->hasParam(QStringLiteral("$blendframes")) && !vmt->boolParam(QStringLiteral("$blendframes"), true)) {
            rendererObj.set(QStringLiteral("m_bBlendFramesSeq0"), false);
        }
        if (vmt->boolParam(QStringLiteral("$maxlumframeblend1"), false)) {
            rendererObj.set(QStringLiteral("m_bMaxLuminanceBlendingSequence0"), true);
        }

        // Screen-size fade/clamp parameters
        if (isSprites || isRopes) {
            if (vmt->hasParam(QStringLiteral("$startfadesize")) && !rendererObj.contains(QStringLiteral("m_flStartFadeSize"))) {
                rendererObj.set(QStringLiteral("m_flStartFadeSize"),
                                static_cast<double>(vmt->floatParam(QStringLiteral("$startfadesize"), 0.5f)));
            }
            if (vmt->hasParam(QStringLiteral("$endfadesize")) && !rendererObj.contains(QStringLiteral("m_flEndFadeSize"))) {
                rendererObj.set(QStringLiteral("m_flEndFadeSize"),
                                static_cast<double>(vmt->floatParam(QStringLiteral("$endfadesize"), 0.75f)));
            }
            if (vmt->hasParam(QStringLiteral("$minsize")) && !rendererObj.contains(QStringLiteral("m_flMinSize"))) {
                rendererObj.set(QStringLiteral("m_flMinSize"),
                                static_cast<double>(vmt->floatParam(QStringLiteral("$minsize"), 0.0f)));
            }
            if (vmt->hasParam(QStringLiteral("$maxsize")) && !rendererObj.contains(QStringLiteral("m_flMaxSize"))) {
                rendererObj.set(QStringLiteral("m_flMaxSize"),
                                static_cast<double>(vmt->floatParam(QStringLiteral("$maxsize"), 5000.0f)));
            }
        }

        // Distance alpha / soft edges / outline (SpriteCard -> C_OP_RenderSprites)
        if (isSprites) {
            if (vmt->boolParam(QStringLiteral("$distancealpha"), false)) {
                rendererObj.set(QStringLiteral("m_bDistanceAlpha"), true);
            }
            if (vmt->boolParam(QStringLiteral("$softedges"), false)) {
                rendererObj.set(QStringLiteral("m_bSoftEdges"), true);
                if (vmt->hasParam(QStringLiteral("$edgesoftnessstart"))) {
                    rendererObj.set(QStringLiteral("m_flEdgeSoftnessStart"),
                                    static_cast<double>(vmt->floatParam(QStringLiteral("$edgesoftnessstart"), 0.6f)));
                }
                if (vmt->hasParam(QStringLiteral("$edgesoftnessend"))) {
                    rendererObj.set(QStringLiteral("m_flEdgeSoftnessEnd"),
                                    static_cast<double>(vmt->floatParam(QStringLiteral("$edgesoftnessend"), 0.5f)));
                }
            }
            if (vmt->boolParam(QStringLiteral("$outline"), false)) {
                rendererObj.set(QStringLiteral("m_bOutline"), true);
                if (const auto col = vmt->colorParam(QStringLiteral("$outlinecolor"))) {
                    rendererObj.set(QStringLiteral("m_OutlineColor"),
                                    Kv3Array::fromColor4(
                                        static_cast<std::uint8_t>(std::clamp(col->r * 255.0f, 0.0f, 255.0f)),
                                        static_cast<std::uint8_t>(std::clamp(col->g * 255.0f, 0.0f, 255.0f)),
                                        static_cast<std::uint8_t>(std::clamp(col->b * 255.0f, 0.0f, 255.0f)),
                                        255));
                }
                if (vmt->hasParam(QStringLiteral("$outlinealpha"))) {
                    const float oa = vmt->floatParam(QStringLiteral("$outlinealpha"), 1.0f);
                    rendererObj.set(QStringLiteral("m_nOutlineAlpha"),
                                    static_cast<int>(std::clamp(oa * 255.0f, 0.0f, 255.0f)));
                }
                if (vmt->hasParam(QStringLiteral("$outlinestart0"))) {
                    rendererObj.set(QStringLiteral("m_flOutlineStart0"),
                                    static_cast<double>(vmt->floatParam(QStringLiteral("$outlinestart0"), 0.0f)));
                }
                if (vmt->hasParam(QStringLiteral("$outlinestart1"))) {
                    rendererObj.set(QStringLiteral("m_flOutlineStart1"),
                                    static_cast<double>(vmt->floatParam(QStringLiteral("$outlinestart1"), 0.0f)));
                }
                if (vmt->hasParam(QStringLiteral("$outlineend0"))) {
                    rendererObj.set(QStringLiteral("m_flOutlineEnd0"),
                                    static_cast<double>(vmt->floatParam(QStringLiteral("$outlineend0"), 0.0f)));
                }
                if (vmt->hasParam(QStringLiteral("$outlineend1"))) {
                    rendererObj.set(QStringLiteral("m_flOutlineEnd1"),
                                    static_cast<double>(vmt->floatParam(QStringLiteral("$outlineend1"), 0.0f)));
                }
            }
        }

        // Refract shader
        if (shaderLower == QLatin1String("refract")) {
            rendererObj.set(QStringLiteral("m_bRefract"), true);
            const float refractAmt = vmt->floatParam(QStringLiteral("$refractamount"), 0.1f);
            rendererObj.set(QStringLiteral("m_flRefractAmount"), static_cast<double>(refractAmt));
            if (vmt->hasParam(QStringLiteral("$bluramount"))) {
                rendererObj.set(QStringLiteral("m_nRefractBlurRadius"),
                                vmt->intParam(QStringLiteral("$bluramount"), 1));
                rendererObj.set(QStringLiteral("m_nRefractBlurType"), QStringLiteral("BLURFILTER_BOX"));
            }
        }
    }

    // Texture input array
    if (!vtexPath.isEmpty()) {
        Kv3Array textures;
        Kv3Object tex0;
        tex0.set(QStringLiteral("m_hTexture"), Kv3Value::resource(vtexPath));
        if (resolvedMat && resolvedMat->isNormalMap) {
            tex0.set(QStringLiteral("m_nTextureType"), QStringLiteral("SPRITECARD_TEXTURE_NORMALMAP"));
        }

        if (isTrails) {
            Kv3Object controls;
            controls.set(QStringLiteral("m_flFinalTextureScaleV"), makeFloatLiteral(-1.0));
            controls.set(QStringLiteral("m_flFinalTextureOffsetV"), makeFloatLiteral(1.0));
            tex0.set(QStringLiteral("m_TextureControls"), std::move(controls));
        } else if (isRopes) {
            Kv3Object controls;
            controls.set(QStringLiteral("m_flFinalTextureScaleU"), makeFloatLiteral(-1.0));
            tex0.set(QStringLiteral("m_TextureControls"), std::move(controls));
        }

        textures.append(std::move(tex0));

        // Dual sequence ($dualsequence 1)
        if (vmt && vmt->boolParam(QStringLiteral("$dualsequence"), false)) {
            Kv3Object tex1;
            tex1.set(QStringLiteral("m_hTexture"),
                     Kv3Value::resource(vtex2Path.isEmpty() ? vtexPath : vtex2Path));
            const bool zoomSeq2 = vmt->hasParam(QStringLiteral("$zoomanimateseq2"))
                && std::abs(vmt->floatParam(QStringLiteral("$zoomanimateseq2"), 0.0f)) > 1e-4f;
            tex1.set(QStringLiteral("m_nTextureType"),
                     zoomSeq2 ? QStringLiteral("SPRITECARD_TEXTURE_ZOOM")
                              : QStringLiteral("SPRITECARD_TEXTURE_DIFFUSE"));
            const int seqBlend = vmt->intParam(QStringLiteral("$sequence_blend_mode"), 0);
            if (seqBlend == 1) {
                tex1.set(QStringLiteral("m_nTextureBlendMode"), QStringLiteral("SPRITECARD_TEXTURE_BLEND_ADD"));
            } else if (seqBlend == 2) {
                tex1.set(QStringLiteral("m_nTextureBlendMode"), QStringLiteral("SPRITECARD_TEXTURE_BLEND_MULTIPLY"));
            } else {
                tex1.set(QStringLiteral("m_nTextureBlendMode"), QStringLiteral("SPRITECARD_TEXTURE_BLEND_AVERAGE"));
            }
            if (zoomSeq2) {
                Kv3Object controls1;
                controls1.set(QStringLiteral("m_flZoomScale"),
                              makeFloatLiteral(static_cast<double>(vmt->floatParam(QStringLiteral("$zoomanimateseq2"), 1.0f))));
                tex1.set(QStringLiteral("m_TextureControls"), std::move(controls1));
            }
            textures.append(std::move(tex1));
        }

        rendererObj.set(QStringLiteral("m_vecTexturesInput"), std::move(textures));
    } else if (!system.material.trimmed().isEmpty()) {
        result.warnings.append(QCoreApplication::translate(
            "ParticleTranslator",
            "[%1] Material '%2' was not resolved to a .vtex path; renderer emitted without texture binding.")
                                   .arg(system.name, system.material));
    }

    applyVisibilityInputs(op, isTrails || isRopes, system.name, rendererObj, result);
}

QSet<int> collectWrittenControlPoints(const PcfSystemDefinition& system)
{
    QSet<int> writtenCps;
    writtenCps.insert(0); // CP0 is always supplied by the entity/emitter

    auto scanSlot = [&](const QVector<PcfOperator>& ops, ParticleSourceSlot slot) {
        for (const auto& op : ops) {
            const auto* desc = ParticleOperatorCatalog::findOperator(op.rawFunctionName, slot);
            if (!desc) {
                continue;
            }
            const QString& cls = desc->cs2ClassName;
            if (cls == QLatin1String("C_OP_SetControlPointPositions")) {
                writtenCps.insert(attrInt(op, u"first control point number", 1));
                writtenCps.insert(attrInt(op, u"second control point number", 2));
                writtenCps.insert(attrInt(op, u"third control point number", 3));
                writtenCps.insert(attrInt(op, u"fourth control point number", 4));
            } else if (cls == QLatin1String("C_OP_SetSingleControlPointPosition")
                       || cls == QLatin1String("C_OP_SetRandomControlPointPosition")
                       || cls == QLatin1String("C_OP_SetControlPointToPlayer")) {
                writtenCps.insert(attrInt(op, u"control point number", 1));
            } else if (cls == QLatin1String("C_OP_SetControlPointToCenter")) {
                writtenCps.insert(attrInt(op, u"control point number to set", 1));
            } else if (cls == QLatin1String("C_OP_SetControlPointToImpactPoint")) {
                writtenCps.insert(attrInt(op, u"control point to set", 1));
            } else if (cls == QLatin1String("C_OP_RemapCPtoCP")) {
                writtenCps.insert(attrInt(op, u"output control point number", 1));
            } else if (cls == QLatin1String("C_OP_RemapSpeedtoCP")) {
                writtenCps.insert(attrInt(op, u"output control point", 1));
            }
        }
    };

    scanSlot(system.operators, ParticleSourceSlot::Operator);
    return writtenCps;
}

uint32_t computeSingleWriterMask(const PcfOperator& op, const OperatorDescriptor& desc)
{
    if (desc.defaultWrittenAttrMask != 0) {
        if (desc.specialKind == OperatorSpecialKind::RemapTransformOrientation
            && attrBool(op, u"write normal instead of rotation", false)) {
            return particleAttributeBit(ParticleAttributeId::Normal);
        }
        return desc.defaultWrittenAttrMask;
    }
    if (!desc.outputFieldAttrLower.isEmpty()) {
        const int fieldId = attrInt(op, desc.outputFieldAttrLower, desc.defaultOutputField);
        return particleAttributeBit(fieldId);
    }
    return particleAttributeBit(desc.defaultOutputField);
}

bool translateSingleOperator(const PcfSystemDefinition& system,
                             const PcfOperator& op,
                             const OperatorDescriptor& desc,
                             const ParticleTranslateInput& input,
                             const QSet<int>& writtenCps,
                             Kv3Object& outObj,
                             Kv3Array& extraOperators,
                             ParticleTranslateResult& result)
{
    outObj.set(QStringLiteral("_class"), desc.cs2ClassName);
    applyCommonFunctionAttributes(op, outObj);
    applyMappedFields(op, desc, outObj);

    const ResolvedParticleMaterial* resolvedMat = findResolvedMaterial(input.resolvedMaterials, system.material);

    switch (desc.specialKind) {
    case OperatorSpecialKind::Standard:
        break;

    case OperatorSpecialKind::InitFloatRandom:
        translateInitFloatRandom(op, desc, outObj);
        break;

    case OperatorSpecialKind::InitFloatRemapScalar:
        translateInitFloatRemapScalar(op, outObj);
        break;

    case OperatorSpecialKind::InitFloatRemapCpToScalar:
        translateInitFloatRemapCpToScalar(op, outObj);
        break;

    case OperatorSpecialKind::CreateWithinSphere: {
        // Compensation #5: Normalize PT_TYPE_CONTROL_POINT_RANGE -> PT_TYPE_CONTROL_POINT
        const int cpNum = attrInt(op, u"control_point_number", attrInt(op, u"control point number", 0));
        outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(cpNum));
        if (attrBool(op, u"randomly distribute to highest supplied control point", false)) {
            result.compensatedIssues++;
            result.warnings.append(QCoreApplication::translate(
                "ParticleTranslator",
                "[%1] Position Within Sphere Random requested multi-CP distribution; normalized to PT_TYPE_CONTROL_POINT (CP%2) for bv=12.")
                                       .arg(system.name)
                                       .arg(cpNum));
        }
        break;
    }

    case OperatorSpecialKind::CreateSequentialPath: {
        // Compensation #6: V2 sequential path upgrade
        populatePathParams(op, outObj);
        if (!outObj.contains(QStringLiteral("m_flNumToAssign"))) {
            outObj.set(QStringLiteral("m_flNumToAssign"), makeFloatLiteral(static_cast<double>(std::max(1, system.maxParticles))));
        }
        result.compensatedIssues++;
        break;
    }

    case OperatorSpecialKind::CreateFromCPs: {
        if (!outObj.contains(QStringLiteral("m_nMinCP"))) {
            outObj.set(QStringLiteral("m_nMinCP"), 0);
        }
        if (attrBool(op, u"use highest supplied end point", false) && !outObj.contains(QStringLiteral("m_nMaxCP"))) {
            outObj.set(QStringLiteral("m_nMaxCP"), 63);
        }
        break;
    }

    case OperatorSpecialKind::RenderSprites: {
        // Compensation #3: Sprite m_nAnimationType normalization
        const bool fitLifetime = attrBool(op, u"animation_fit_lifetime", false);
        if (fitLifetime) {
            outObj.set(QStringLiteral("m_nAnimationType"), QStringLiteral("ANIMATION_TYPE_FIT_LIFETIME"));
            if (attrBool(op, u"use animation rate as fps", false)) {
                outObj.remove(QStringLiteral("m_bAnimateInFPS"));
                result.compensatedIssues++;
            }
        } else {
            outObj.set(QStringLiteral("m_nAnimationType"), QStringLiteral("ANIMATION_TYPE_FIXED_RATE"));
        }
        applyVmtAndRendererCommon(system, op, input.policy, resolvedMat, true, false, false, outObj, result);
        break;
    }

    case OperatorSpecialKind::RenderTrails: {
        outObj.set(QStringLiteral("m_flRadiusScale"), makeFloatLiteral(0.5));
        if (const auto* constrainAttr = op.findAttribute(u"constrain radius to length")) {
            if (const auto b = constrainAttr->asBool(); b && *b) {
                outObj.set(QStringLiteral("m_flConstrainRadiusToLengthRatio"), 1.0);
            }
        }
        if (const auto* tailColorAttr = op.findAttribute(u"tail color and alpha scale factor")) {
            if (const auto v4 = tailColorAttr->asVec4()) {
                outObj.set(QStringLiteral("m_vecTailColorScale"),
                           makeVecLiteral(DmxVec3{v4->x, v4->y, v4->z}));
                outObj.set(QStringLiteral("m_flTailAlphaScale"), makeFloatLiteral(static_cast<double>(v4->w)));
            }
        }
        applyVmtAndRendererCommon(system, op, input.policy, resolvedMat, false, true, false, outObj, result);
        break;
    }

    case OperatorSpecialKind::RenderRopes: {
        outObj.set(QStringLiteral("m_flRadiusScale"), makeFloatLiteral(0.5));
        if (const auto* sub = op.findAttribute(u"subdivision_count")) {
            if (const auto i = sub->asInt()) {
                outObj.set(QStringLiteral("m_nMinTesselation"), *i);
                outObj.set(QStringLiteral("m_nMaxTesselation"), *i);
            }
        }
        applyVmtAndRendererCommon(system, op, input.policy, resolvedMat, false, false, true, outObj, result);
        break;
    }

    case OperatorSpecialKind::RenderModels: {
        Kv3Array modelList;
        static const QStringList kModelAttrs = {
            QStringLiteral("sequence 0 model"),
            QStringLiteral("sequence 1 model"),
            QStringLiteral("sequence 2 model"),
            QStringLiteral("sequence 3 model"),
        };
        for (const auto& attrName : kModelAttrs) {
            const QString rawModel = attrString(op, attrName).trimmed();
            if (rawModel.isEmpty()) {
                continue;
            }
            const QString normVmdl = ParticleTranslator::normalizeModelVmdlPath(rawModel);
            Kv3Object modelRef;
            modelRef.set(QStringLiteral("m_model"), Kv3Value::resource(normVmdl));
            modelList.append(std::move(modelRef));

            if (input.availableModels && !input.availableModels->contains(normVmdl)) {
                result.warnings.append(QCoreApplication::translate(
                    "ParticleTranslator",
                    "[%1] Model particle references '%2' which was not found in CS2 native assets or converted models.")
                                           .arg(system.name, normVmdl));
            }
        }
        if (!modelList.isEmpty()) {
            outObj.set(QStringLiteral("m_ModelList"), std::move(modelList));
        }
        applyVisibilityInputs(op, false, system.name, outObj, result);
        break;
    }

    case OperatorSpecialKind::RenderLights: {
        outObj.set(QStringLiteral("m_nLightType"), QStringLiteral("PARTICLE_LIGHT_TYPE_POINT"));
        result.compensatedIssues++;
        result.warnings.append(QCoreApplication::translate(
            "ParticleTranslator",
            "[%1] Upgraded obsolete renderer 'render_lights' to C_OP_RenderStandardLight.")
                                   .arg(system.name));
        break;
    }

    case OperatorSpecialKind::RenderScreenVelocityRotate: {
        outObj.set(QStringLiteral("m_nOrientationType"), QStringLiteral("PARTICLE_ORIENTATION_SCREEN_ALIGNED"));
        outObj.set(QStringLiteral("m_nAnimationType"), QStringLiteral("ANIMATION_TYPE_FIXED_RATE"));
        applyVmtAndRendererCommon(system, op, input.policy, resolvedMat, true, false, false, outObj, result);

        Kv3Object orientOp;
        orientOp.set(QStringLiteral("_class"), QStringLiteral("C_OP_Orient2DRelToCP"));
        extraOperators.append(std::move(orientOp));

        result.compensatedIssues++;
        result.warnings.append(QCoreApplication::translate(
            "ParticleTranslator",
            "[%1] Replaced obsolete renderer 'render_screen_velocity_rotate' with C_OP_RenderSprites + C_OP_Orient2DRelToCP.")
                                   .arg(system.name));
        break;
    }

    case OperatorSpecialKind::RenderPoints: {
        outObj.set(QStringLiteral("m_flRadiusScale"), makeFloatLiteral(0.25));
        outObj.set(QStringLiteral("m_nAnimationType"), QStringLiteral("ANIMATION_TYPE_FIXED_RATE"));
        applyVmtAndRendererCommon(system, op, input.policy, resolvedMat, true, false, false, outObj, result);
        result.compensatedIssues++;
        result.warnings.append(QCoreApplication::translate(
            "ParticleTranslator",
            "[%1] Downgraded obsolete renderer 'render_points' to small-radius C_OP_RenderSprites.")
                                   .arg(system.name));
        break;
    }

    case OperatorSpecialKind::ContinuousEmitter: {
        // Compensation #5: Drop m_flEmissionScale (MaxVersion=1)
        if (const auto* es = op.findAttribute(u"scale emission to used control points")) {
            if (const auto d = es->asDouble(); d && *d > 0.0) {
                result.compensatedIssues++;
                result.warnings.append(QCoreApplication::translate(
                    "ParticleTranslator",
                    "[%1] Omitted deprecated 'scale emission to used control points' (m_flEmissionScale) on C_OP_ContinuousEmitter for bv=12.")
                                           .arg(system.name));
            }
        }
        if (attrBool(op, u"use parent particles for emission scaling", false)) {
            outObj.set(QStringLiteral("m_flScalePerParentParticle"), makeFloatLiteral(1.0));
        }
        break;
    }

    case OperatorSpecialKind::InstantaneousEmitter: {
        const int numMax = attrInt(op, u"num_to_emit", 100);
        const int numMin = attrInt(op, u"num_to_emit_minimum", -1);
        if (numMin >= 0 && numMin < numMax) {
            outObj.set(QStringLiteral("m_nParticlesToEmit"),
                       buildRandomFloatInput(static_cast<double>(numMin), static_cast<double>(numMax), 1.0, false));
        } else {
            outObj.set(QStringLiteral("m_nParticlesToEmit"), makeFloatLiteral(static_cast<double>(numMax)));
        }
        break;
    }

    case OperatorSpecialKind::NoiseEmitter: {
        if (const auto* es = op.findAttribute(u"scale emission to used control points")) {
            if (const auto d = es->asDouble(); d && *d > 0.0) {
                result.compensatedIssues++;
                result.warnings.append(QCoreApplication::translate(
                    "ParticleTranslator",
                    "[%1] Omitted deprecated 'scale emission to used control points' (m_flEmissionScale) on C_OP_NoiseEmitter for bv=12.")
                                           .arg(system.name));
            }
        }
        break;
    }

    case OperatorSpecialKind::MaintainEmitter:
        break;

    case OperatorSpecialKind::PositionLock: {
        const int cp = attrInt(op, u"control_point_number", attrInt(op, u"control point number", 0));
        outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(cp));
        break;
    }

    case OperatorSpecialKind::LockToBone: {
        const int cp = attrInt(op, u"control_point_number", attrInt(op, u"control point number", 0));
        outObj.set(QStringLiteral("m_transformInput"), makeTransformFromCp(cp));
        break;
    }

    case OperatorSpecialKind::AttractToCP: {
        const int cp = attrInt(op, u"control point number", attrInt(op, u"control_point_number", 0));
        outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(cp));
        break;
    }

    case OperatorSpecialKind::DistanceToTransform: {
        const int cp = attrInt(op, u"control point", attrInt(op, u"control point number", 0));
        outObj.set(QStringLiteral("m_TransformStart"), makeTransformFromCp(cp));
        applySetMethodFromS1Flags(op, outObj);
        break;
    }

    case OperatorSpecialKind::DistanceBetweenTransforms:
    case OperatorSpecialKind::PercentageBetweenTransforms: {
        const int cpStart = attrInt(op, u"starting control point", attrInt(op, u"start control point number", 0));
        const int cpEnd = attrInt(op, u"ending control point", attrInt(op, u"end control point number", 1));
        outObj.set(QStringLiteral("m_TransformStart"), makeTransformFromCp(cpStart));
        outObj.set(QStringLiteral("m_TransformEnd"), makeTransformFromCp(cpEnd));
        applySetMethodFromS1Flags(op, outObj);
        break;
    }

    case OperatorSpecialKind::RemapTransformToVector: {
        const int cp = attrInt(op, u"input control point number", 0);
        outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(cp));
        if (const auto* lcp = op.findAttribute(u"local space control point")) {
            if (const auto i = lcp->asInt(); i && *i >= 0) {
                outObj.set(QStringLiteral("m_LocalSpaceTransform"), makeTransformFromCp(*i));
            }
        }
        applySetMethodFromS1Flags(op, outObj);
        break;
    }

    case OperatorSpecialKind::RemapTransformOrientation:
    case OperatorSpecialKind::RemapTransformToVelocity: {
        const int cp = attrInt(op, u"control point", attrInt(op, u"control point number", 0));
        outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(cp));
        break;
    }

    case OperatorSpecialKind::RemapTransformVisibility: {
        const int cp = attrInt(op, u"control point", attrInt(op, u"control point number", 0));
        outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(cp));
        applySetMethodFromS1Flags(op, outObj);
        break;
    }

    case OperatorSpecialKind::VelocityFromCP: {
        const int cp = attrInt(op, u"control point number", attrInt(op, u"control_point_number", 0));
        Kv3Object velInput;
        velInput.set(QStringLiteral("m_nType"), QStringLiteral("PVEC_TYPE_CP_VALUE"));
        velInput.set(QStringLiteral("m_nControlPoint"), cp);
        outObj.set(QStringLiteral("m_velocityInput"), std::move(velInput));
        break;
    }

    case OperatorSpecialKind::VelocityNoise: {
        if (const auto* cpAttr = op.findAttribute(u"control point number")) {
            if (const auto i = cpAttr->asInt(); i && *i >= 0) {
                outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(*i));
            }
        }
        break;
    }

    case OperatorSpecialKind::RingWave: {
        const int cp = attrInt(op, u"control point number", attrInt(op, u"control_point_number", 0));
        outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(cp));
        break;
    }

    case OperatorSpecialKind::PositionOffset: {
        if (const auto* cpAttr = op.findAttribute(u"control_point_number")) {
            if (const auto i = cpAttr->asInt(); i && *i != 0) {
                outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(*i));
            }
        } else if (const auto* cpAttr2 = op.findAttribute(u"control point number")) {
            if (const auto i = cpAttr2->asInt(); i && *i != 0) {
                outObj.set(QStringLiteral("m_TransformInput"), makeTransformFromCp(*i));
            }
        }
        break;
    }

    case OperatorSpecialKind::TwistAroundAxis: {
        // Compensation #6: Warn if TwistAroundAxis references a non-zero CP without an upstream writer
        const int cp = attrInt(op, u"control point",
                               attrInt(op, u"control point number",
                                       attrInt(op, u"control_point_number", 0)));
        if (cp > 0 && !writtenCps.contains(cp)) {
            result.compensatedIssues++;
            result.warnings.append(QCoreApplication::translate(
                "ParticleTranslator",
                "[%1] C_OP_TwistAroundAxis references CP%2 with no in-system CP writer (in bv>=3 it rotates around CP%2 instead of CP0).")
                                       .arg(system.name)
                                       .arg(cp));
        }
        break;
    }

    case OperatorSpecialKind::PlaceOnGround: {
        if (attrBool(op, u"kill on no collision", false)) {
            outObj.set(QStringLiteral("m_nTraceMissBehavior"), QStringLiteral("PARTICLE_TRACE_MISS_BEHAVIOR_KILL"));
        }
        break;
    }

    case OperatorSpecialKind::ConstrainDistanceToPath:
        populatePathParams(op, outObj, QStringLiteral("m_PathParameters"));
        break;

    case OperatorSpecialKind::MaintainSequentialPath:
    case OperatorSpecialKind::LockToSavedSequentialPath:
    case OperatorSpecialKind::CreateAlongPath:
        populatePathParams(op, outObj, QStringLiteral("m_PathParams"));
        break;

    case OperatorSpecialKind::ControlpointLight:
        break;

    case OperatorSpecialKind::NormalAlignToCP: {
        const int cp = attrInt(op, u"control point", attrInt(op, u"control point number", 0));
        outObj.set(QStringLiteral("m_transformInput"), makeTransformFromCp(cp));
        if (const auto* axisAttr = op.findAttribute(u"control point axis")) {
            if (const auto i = axisAttr->asInt()) {
                outObj.set(QStringLiteral("m_nControlPointAxis"), cpAxisToString(*i));
            }
        }
        break;
    }

    case OperatorSpecialKind::WorldTraceConstraint:
        break;

    case OperatorSpecialKind::DistanceToCPInit:
    case OperatorSpecialKind::RemapScalarToVector:
    case OperatorSpecialKind::RemapSpeed:
    case OperatorSpecialKind::RemapDotProduct:
        applySetMethodFromS1Flags(op, outObj);
        break;

    case OperatorSpecialKind::SetSingleControlPointPosition: {
        const int headCp = attrInt(op, u"control point to offset positions from", 0);
        if (headCp != 0) {
            outObj.set(QStringLiteral("m_transformInput"), makeTransformFromCp(headCp));
        }
        break;
    }
    }

    return true;
}

void emitRootSystemAttributes(const PcfSystemDefinition& system,
                              const ParticleTranslateInput& input,
                              Kv3Object& root,
                              ParticleTranslateResult& result)
{
    root.set(QStringLiteral("_class"), QStringLiteral("CParticleSystemDefinition"));
    root.set(QStringLiteral("m_nBehaviorVersion"), 12);
    root.set(QStringLiteral("m_bShouldHitboxesFallbackToRenderBounds"), false);

    root.set(QStringLiteral("m_nMaxParticles"), system.maxParticles);
    if (system.initialParticles > 0) {
        root.set(QStringLiteral("m_nInitialParticles"), system.initialParticles);
    }
    if (system.groupId != 0) {
        root.set(QStringLiteral("m_nGroupID"), system.groupId);
    }

    const DmxColor defaultColor{255, 255, 255, 255};
    if (!(system.color == defaultColor)) {
        root.set(QStringLiteral("m_ConstantColor"),
                 Kv3Array::fromColor4(system.color.r, system.color.g, system.color.b, system.color.a));
    }
    if (std::abs(system.radius - 5.0f) > 1e-4f || system.findSystemAttribute(u"radius") != nullptr) {
        root.set(QStringLiteral("m_flConstantRadius"), static_cast<double>(system.radius));
    }
    if (std::abs(system.rotation) > 1e-4f) {
        root.set(QStringLiteral("m_flConstantRotation"), static_cast<double>(system.rotation));
    }
    if (std::abs(system.rotationSpeed) > 1e-4f) {
        root.set(QStringLiteral("m_flConstantRotationSpeed"), static_cast<double>(system.rotationSpeed));
    }
    if (const auto* lifeAttr = system.findSystemAttribute(u"lifetime")) {
        if (const auto d = lifeAttr->asDouble()) {
            root.set(QStringLiteral("m_flConstantLifespan"), *d);
        }
    }
    if (system.sequenceNumber != 0) {
        root.set(QStringLiteral("m_nConstantSequenceNumber"), system.sequenceNumber);
    }
    if (system.sequenceNumber1 != 0) {
        root.set(QStringLiteral("m_nConstantSequenceNumber1"), system.sequenceNumber1);
    }

    const DmxVec3 defMin{-10.0f, -10.0f, -10.0f};
    const DmxVec3 defMax{10.0f, 10.0f, 10.0f};
    if (!(system.boundingBoxMin == defMin)) {
        root.set(QStringLiteral("m_BoundingBoxMin"),
                 Kv3Array::fromVec3(system.boundingBoxMin.x, system.boundingBoxMin.y, system.boundingBoxMin.z));
    }
    if (!(system.boundingBoxMax == defMax)) {
        root.set(QStringLiteral("m_BoundingBoxMax"),
                 Kv3Array::fromVec3(system.boundingBoxMax.x, system.boundingBoxMax.y, system.boundingBoxMax.z));
    }

    if (std::abs(system.cullRadius) > 1e-4f) {
        root.set(QStringLiteral("m_flCullRadius"), static_cast<double>(system.cullRadius));
    }
    if (std::abs(system.cullCost - 1.0f) > 1e-4f) {
        root.set(QStringLiteral("m_flCullFillCost"), static_cast<double>(system.cullCost));
    }
    if (system.cullControlPoint != 0) {
        root.set(QStringLiteral("m_nCullControlPoint"), system.cullControlPoint);
    }

    auto resolveRef = [&](const QString& targetSys, const char* cs2Field, const char* label) {
        if (targetSys.trimmed().isEmpty()) {
            return;
        }
        const QString resolved = resolveSystemVpcfPath(input.systemVpcfPathMap, targetSys);
        if (!resolved.isEmpty()) {
            root.set(QString::fromLatin1(cs2Field), Kv3Value::resource(resolved));
        } else {
            result.warnings.append(QCoreApplication::translate(
                "ParticleTranslator",
                "[%1] Unresolved %2 particle system reference '%3'.")
                                       .arg(system.name, QString::fromLatin1(label), targetSys));
        }
    };

    resolveRef(system.cullReplacementDefinition, "m_pszCullReplacementName", "cull replacement");
    if (system.fallbackMaxCount >= 0) {
        root.set(QStringLiteral("m_nFallbackMaxCount"), system.fallbackMaxCount);
    }
    resolveRef(system.fallbackReplacementDefinition, "m_hFallback", "fallback");
    resolveRef(system.lowViolenceDefinition, "m_hLowViolenceDef", "low violence");

    if (const auto* freeze = system.findSystemAttribute(u"freeze simulation after time")) {
        if (const auto d = freeze->asDouble(); d && *d > 0.0) {
            root.set(QStringLiteral("m_flStopSimulationAfterTime"), *d);
        }
    }
    if (system.findSystemAttribute(u"maximum time step") != nullptr) {
        root.set(QStringLiteral("m_flMaximumTimeStep"), static_cast<double>(system.maxTimeStep));
    }
    if (system.findSystemAttribute(u"minimum simulation time step") != nullptr) {
        root.set(QStringLiteral("m_flMinimumTimeStep"), static_cast<double>(system.minTimeStep));
    }
    if (const auto* maxSim = system.findSystemAttribute(u"maximum sim tick rate")) {
        if (const auto d = maxSim->asDouble(); d && *d > 0.0) {
            root.set(QStringLiteral("m_flMaximumSimTime"), *d);
        }
    }
    if (const auto* minSim = system.findSystemAttribute(u"minimum sim tick rate")) {
        if (const auto d = minSim->asDouble(); d && *d > 0.0) {
            root.set(QStringLiteral("m_flMinimumSimTime"), *d);
        }
    }
    if (const auto* minFrames = system.findSystemAttribute(u"minimum rendered frames")) {
        if (const auto i = minFrames->asInt(); i && *i > 0) {
            root.set(QStringLiteral("m_nMinimumFrames"), *i);
        }
    }
    if (system.minCpuLevel > 0) {
        root.set(QStringLiteral("m_nMinCPULevel"), system.minCpuLevel);
    }
    if (system.minGpuLevel > 0) {
        root.set(QStringLiteral("m_nMinGPULevel"), system.minGpuLevel);
    }
    if (std::abs(system.timeToSleep) > 1e-4f) {
        root.set(QStringLiteral("m_flNoDrawTimeToGoToSleep"), static_cast<double>(system.timeToSleep));
    }
    if (std::abs(system.maxDrawDistance - 100000.0f) > 1e-2f) {
        root.set(QStringLiteral("m_flMaxDrawDistance"), static_cast<double>(system.maxDrawDistance));
    }
    if (const auto* minAgg = system.findSystemAttribute(u"minimum free particles to aggregate")) {
        if (const auto i = minAgg->asInt(); i && *i > 0) {
            root.set(QStringLiteral("m_nAggregationMinAvailableParticles"), *i);
        }
    }
    if (const auto* aggRad = system.findSystemAttribute(u"aggregation radius")) {
        if (const auto d = aggRad->asDouble(); d && *d > 0.0) {
            root.set(QStringLiteral("m_flAggregateRadius"), *d);
        }
    }
    if (system.batchParticleSystems) {
        root.set(QStringLiteral("m_bShouldBatch"), true);
    }
    if (system.viewModelEffect) {
        root.set(QStringLiteral("m_nViewModelEffect"), QStringLiteral("INHERITABLE_BOOL_TRUE"));
    }
    if (system.screenSpaceEffect) {
        root.set(QStringLiteral("m_bScreenSpaceEffect"), true);
    }
    if (const auto* skipCp = system.findSystemAttribute(u"control point to disable rendering if it is the camera")) {
        if (const auto i = skipCp->asInt(); i && *i >= 0) {
            root.set(QStringLiteral("m_nSkipRenderControlPoint"), *i);
        }
    }
    if (const auto* allowCp = system.findSystemAttribute(u"control point to only enable rendering if it is the camera")) {
        if (const auto i = allowCp->asInt(); i && *i >= 0) {
            root.set(QStringLiteral("m_nAllowRenderControlPoint"), *i);
        }
    }
}

} // namespace

QString ParticleTranslator::normalizeModelVmdlPath(QStringView rawModelPath)
{
    QString norm = rawModelPath.trimmed().toString().replace(QLatin1Char('\\'), QLatin1Char('/')).toLower();
    while (norm.startsWith(QLatin1Char('/'))) {
        norm.remove(0, 1);
    }
    // Strip ALL redundant leading "models/" prefixes (fixes source1import models/models/ bug)
    while (norm.startsWith(QStringLiteral("models/"))) {
        norm.remove(0, 7);
    }
    if (norm.endsWith(QStringLiteral(".mdl"))) {
        norm.chop(4);
    } else if (norm.endsWith(QStringLiteral(".vmdl"))) {
        norm.chop(5);
    }
    if (norm.isEmpty()) {
        return {};
    }
    return QStringLiteral("models/") + norm + QStringLiteral(".vmdl");
}

Core::Result<ParticleTranslateResult> ParticleTranslator::translate(const ParticleTranslateInput& input)
{
    if (!input.system) {
        return Core::Result<ParticleTranslateResult>::failure(
            ErrorCode::InvalidArgument,
            QCoreApplication::translate("ParticleTranslator", "Particle system definition is null."));
    }

    const PcfSystemDefinition& system = *input.system;
    ParticleTranslateResult result;
    Kv3Object& root = result.vpcfRoot;

    emitRootSystemAttributes(system, input, root, result);

    const QSet<int> writtenCps = collectWrittenControlPoints(system);

    Kv3Array preEmissionArr;
    Kv3Array emittersArr;
    Kv3Array initializersArr;
    Kv3Array operatorsArr;
    Kv3Array forcesArr;
    Kv3Array constraintsArr;
    Kv3Array renderersArr;
    Kv3Array extraOperators;

    auto routeToSlot = [&](ParticleTargetSlot targetSlot, Kv3Object&& obj) {
        switch (targetSlot) {
        case ParticleTargetSlot::PreEmissionOperator:
            preEmissionArr.append(std::move(obj));
            break;
        case ParticleTargetSlot::Emitter:
            emittersArr.append(std::move(obj));
            break;
        case ParticleTargetSlot::Initializer:
            initializersArr.append(std::move(obj));
            break;
        case ParticleTargetSlot::Operator:
            operatorsArr.append(std::move(obj));
            break;
        case ParticleTargetSlot::ForceGenerator:
            forcesArr.append(std::move(obj));
            break;
        case ParticleTargetSlot::Constraint:
            constraintsArr.append(std::move(obj));
            break;
        case ParticleTargetSlot::Renderer:
            renderersArr.append(std::move(obj));
            break;
        case ParticleTargetSlot::Unsupported:
            break;
        }
    };

    auto processNonInitSlot = [&](const QVector<PcfOperator>& ops, PcfOperatorSlot slot) {
        for (const auto& op : ops) {
            const auto* desc = ParticleOperatorCatalog::findOperator(op.rawFunctionName, toSourceSlot(slot));
            if (!desc || desc->targetSlot == ParticleTargetSlot::Unsupported) {
                result.skippedOperators++;
                result.warnings.append(QCoreApplication::translate(
                    "ParticleTranslator",
                    "[%1] Skipped unmapped Source 1 operator '%2'.")
                                           .arg(system.name, op.rawFunctionName));
                continue;
            }
            Kv3Object obj;
            if (translateSingleOperator(system, op, *desc, input, writtenCps, obj, extraOperators, result)) {
                routeToSlot(desc->targetSlot, std::move(obj));
                result.convertedOperators++;
            }
        }
    };

    // Compensation #1: Dead Single-Write Initializer Bitmask Elimination
    // Track exact ParticleAttributeIndex_t bitmask across single-write initializers.
    // Drop any later single-write initializer whose written attribute bits are already
    // completely covered by earlier single-write initializers, then emit surviving
    // single-writers followed by modifiers.
    struct ClassifiedInit {
        const PcfOperator* op = nullptr;
        const OperatorDescriptor* desc = nullptr;
    };
    QVector<ClassifiedInit> survivingSingleWriters;
    QVector<ClassifiedInit> modifiers;
    uint32_t coveredSingleWriteMask = 0;

    for (const auto& op : system.initializers) {
        const auto* desc = ParticleOperatorCatalog::findOperator(op.rawFunctionName, ParticleSourceSlot::Initializer);
        if (!desc || desc->targetSlot == ParticleTargetSlot::Unsupported) {
            result.skippedOperators++;
            result.warnings.append(QCoreApplication::translate(
                "ParticleTranslator",
                "[%1] Skipped unmapped Source 1 initializer '%2'.")
                                       .arg(system.name, op.rawFunctionName));
            continue;
        }

        if (desc->initWriteKind == InitializerWriteKind::SingleWriter) {
            const uint32_t mask = computeSingleWriterMask(op, *desc);
            if (mask != 0 && (mask & ~coveredSingleWriteMask) == 0) {
                result.compensatedIssues++;
                result.warnings.append(QCoreApplication::translate(
                    "ParticleTranslator",
                    "[%1] Eliminated shadowed single-write initializer '%2' (attribute mask 0x%3 already initialized) for bv=12 equivalence.")
                                           .arg(system.name, op.rawFunctionName, QString::number(mask, 16)));
                continue;
            }
            coveredSingleWriteMask |= mask;
            survivingSingleWriters.append({&op, desc});
        } else {
            modifiers.append({&op, desc});
        }
    }

    auto emitInitList = [&](const QVector<ClassifiedInit>& list) {
        for (const auto& item : list) {
            Kv3Object obj;
            if (translateSingleOperator(system, *item.op, *item.desc, input, writtenCps, obj, extraOperators, result)) {
                routeToSlot(item.desc->targetSlot, std::move(obj));
                result.convertedOperators++;
            }
        }
    };
    emitInitList(survivingSingleWriters);
    emitInitList(modifiers);

    // Process remaining 5 slots
    processNonInitSlot(system.emitters, PcfOperatorSlot::Emitter);
    processNonInitSlot(system.operators, PcfOperatorSlot::Operator);
    processNonInitSlot(system.forces, PcfOperatorSlot::Force);
    processNonInitSlot(system.constraints, PcfOperatorSlot::Constraint);
    processNonInitSlot(system.renderers, PcfOperatorSlot::Renderer);

    // Append any synthesized helper operators (e.g. from render_screen_velocity_rotate)
    for (auto& extra : extraOperators.items) {
        operatorsArr.append(std::move(extra));
    }

    if (!preEmissionArr.isEmpty()) {
        root.set(QStringLiteral("m_PreEmissionOperators"), std::move(preEmissionArr));
    }
    if (!emittersArr.isEmpty()) {
        root.set(QStringLiteral("m_Emitters"), std::move(emittersArr));
    }
    if (!initializersArr.isEmpty()) {
        root.set(QStringLiteral("m_Initializers"), std::move(initializersArr));
    }
    if (!operatorsArr.isEmpty()) {
        root.set(QStringLiteral("m_Operators"), std::move(operatorsArr));
    }
    if (!forcesArr.isEmpty()) {
        root.set(QStringLiteral("m_ForceGenerators"), std::move(forcesArr));
    }
    if (!constraintsArr.isEmpty()) {
        root.set(QStringLiteral("m_Constraints"), std::move(constraintsArr));
    }
    if (!renderersArr.isEmpty()) {
        root.set(QStringLiteral("m_Renderers"), std::move(renderersArr));
    }

    // Children
    if (!system.children.isEmpty()) {
        Kv3Array childrenArr;
        for (const auto& child : system.children) {
            const QString resolvedPath = resolveSystemVpcfPath(input.systemVpcfPathMap, child.childSystemName);
            if (resolvedPath.isEmpty()) {
                result.warnings.append(QCoreApplication::translate(
                    "ParticleTranslator",
                    "[%1] Unresolved child particle system '%2'; omitted from m_Children.")
                                           .arg(system.name, child.childSystemName));
                continue;
            }
            Kv3Object childObj;
            childObj.set(QStringLiteral("m_ChildRef"), Kv3Value::resource(resolvedPath));
            if (std::abs(child.delay) > 1e-4f) {
                childObj.set(QStringLiteral("m_flDelay"), static_cast<double>(child.delay));
            }
            if (child.endCap) {
                childObj.set(QStringLiteral("m_bEndCap"), true);
            }
            if (child.disableChild) {
                childObj.set(QStringLiteral("m_bDisableChild"), true);
            }
            childrenArr.append(std::move(childObj));
        }
        if (!childrenArr.isEmpty()) {
            root.set(QStringLiteral("m_Children"), std::move(childrenArr));
        }
    }

    return Core::Result<ParticleTranslateResult>::success(std::move(result));
}

} // namespace Domain::Particle
