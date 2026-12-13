//---------------------------------------------------------------------------
// Filename: NeoForgeManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NeoForgeManifestHandler.h"
//---------------------------------------------------------------------------

#include <QSet>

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
    QStringList loaders;
    if(!MavenMetadata::versions(arg_data, loaders, arg_error)) return false;

    QSet<QString> seen;
    arg_versions.clear();
    for(const QString& loader : loaders)
    {
        const QString version = minecraftVersionFor(loader);
        if(version.isEmpty() || seen.contains(version)) continue;
        seen.insert(version);
        arg_versions.append({version, VersionUtils::guessReleaseType(version), {}});
    }

    return true;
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
    QStringList matches;
    for(const QString& loader : arg_loaders)
    {
        if(minecraftVersionFor(loader) == arg_minecraftVersion) matches.append(loader);
    }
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
