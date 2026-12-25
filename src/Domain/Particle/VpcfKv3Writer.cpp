#include "Domain/Particle/VpcfKv3Writer.h"

#include "Core/KeyValues/Kv3Writer.h"

namespace Domain::Particle {

QString VpcfKv3Writer::writeToString(const Kv3Object& root)
{
    return Core::KeyValues::Kv3Writer::writeToString(
        root,
        QString::fromLatin1(kVpcf66Header),
        Core::KeyValues::Kv3WriteOptions{.floatFormat = Core::KeyValues::Kv3FloatFormat::CompactGeneral});
}

Core::Result<void> VpcfKv3Writer::writeToFile(
    const Kv3Object& root,
    const Core::Path::FilesystemPath& destPath,
    const Core::Path::FilesystemPath& expectedBaseDir)
{
    return Core::KeyValues::Kv3Writer::writeToFile(
        root,
        QString::fromLatin1(kVpcf66Header),
        destPath,
        expectedBaseDir,
        Core::KeyValues::Kv3WriteOptions{.floatFormat = Core::KeyValues::Kv3FloatFormat::CompactGeneral},
        QStringLiteral("Writing VPCF KV3 file"));
}

} // namespace Domain::Particle
