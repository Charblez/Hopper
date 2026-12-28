//---------------------------------------------------------------------------
// Filename: NeoForgeManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NeoForgeManifestHandler.h"
//---------------------------------------------------------------------------

#include "src/flavor/MavenMetadata.h"
#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define NEOFORGE_MAVEN_BASE "https://maven.neoforged.net/releases/net/neoforged/neoforge/"
#define NEOFORGE_FIRST_YEAR_MAJOR 26

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool NeoForgeManifestHandler::parseManifest(const QByteArray& arg_data,
                                            QList<VersionInfo>& arg_versions,
                                            QString& arg_error) const
{
    return MavenMetadata::minecraftVersions(arg_data, &minecraftVersionFor, arg_versions, arg_error);
}

bool NeoForgeManifestHandler::parseSecondaries(const QByteArray& arg_data,
                                               const QString& arg_version,
                                               QStringList& arg_secondaries,
                                               QString& arg_error) const
{
    QStringList loaders;
    if(!MavenMetadata::versions(arg_data, loaders, arg_error)) return false;
    arg_secondaries = loadersFor(loaders, arg_version);
    return true;
}

QString NeoForgeManifestHandler::mavenBaseUrl()
{
    return NEOFORGE_MAVEN_BASE;
}

QString NeoForgeManifestHandler::minecraftVersionFor(const QString& arg_loader)
{
    const QList<int> parts = VersionUtils::numericParts(arg_loader);
    if(parts.size() < 2) return {};

    const int major = parts[0];
    const int minor = parts[1];

    if(major >= NEOFORGE_FIRST_YEAR_MAJOR)
    {
        const int patch = parts.value(2);
        return patch == 0 ? QString("%1.%2").arg(major).arg(minor)
                          : QString("%1.%2.%3").arg(major).arg(minor).arg(patch);
    }

    //NeoForge's own releases began with 1.20.2
    if(major < 20) return {};
    return minor == 0 ? QString("1.%1").arg(major)
                      : QString("1.%1.%2").arg(major).arg(minor);
}

QStringList NeoForgeManifestHandler::loadersFor(const QStringList& arg_loaders,
                                                const QString& arg_minecraftVersion)
{
    QStringList matches = MavenMetadata::artifactsTargeting(arg_loaders, arg_minecraftVersion,
                                                            &minecraftVersionFor);
    VersionUtils::sortNewestFirst(matches);
    return matches;
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString NeoForgeManifestHandler::mf_manifestUrl() const
{
    return mavenBaseUrl() + "maven-metadata.xml";
}

QString NeoForgeManifestHandler::mf_secondariesUrl(const QString& arg_version) const
{
    Q_UNUSED(arg_version)
    return mf_manifestUrl();
}
