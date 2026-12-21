//---------------------------------------------------------------------------
// Filename: ForgeManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ForgeManifestHandler.h"
//---------------------------------------------------------------------------

#include <algorithm>

#include "src/flavor/MavenMetadata.h"
#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define FORGE_MAVEN_BASE "https://maven.minecraftforge.net/net/minecraftforge/forge/"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ForgeManifestHandler::parseManifest(const QByteArray& arg_data,
                                         QList<VersionInfo>& arg_versions,
                                         QString& arg_error) const
{
    return MavenMetadata::minecraftVersions(arg_data, &minecraftVersionFor, arg_versions, arg_error);
}

bool ForgeManifestHandler::parseSecondaries(const QByteArray& arg_data,
                                            const QString& arg_version,
                                            QStringList& arg_secondaries,
                                            QString& arg_error) const
{
    QStringList artifacts;
    if(!MavenMetadata::versions(arg_data, artifacts, arg_error)) return false;
    arg_secondaries = artifactsFor(artifacts, arg_version);
    return true;
}

QString ForgeManifestHandler::mavenBaseUrl()
{
    return FORGE_MAVEN_BASE;
}

QString ForgeManifestHandler::minecraftVersionFor(const QString& arg_artifact)
{
    const qsizetype dash = arg_artifact.indexOf('-');
    return dash > 0 ? arg_artifact.left(dash) : QString();
}

QStringList ForgeManifestHandler::artifactsFor(const QStringList& arg_artifacts,
                                               const QString& arg_minecraftVersion)
{
    QStringList matches = MavenMetadata::artifactsTargeting(arg_artifacts, arg_minecraftVersion,
                                                            &minecraftVersionFor);

    //Compare the forge part; the minecraft part is identical
    std::stable_sort(matches.begin(), matches.end(), [](const QString& arg_left, const QString& arg_right)
    {
        return VersionUtils::compare(arg_left.section('-', 1, 1), arg_right.section('-', 1, 1)) > 0;
    });
    return matches;
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString ForgeManifestHandler::mf_manifestUrl() const
{
    return mavenBaseUrl() + "maven-metadata.xml";
}

QString ForgeManifestHandler::mf_secondariesUrl(const QString& arg_version) const
{
    Q_UNUSED(arg_version)
    return mf_manifestUrl();
}
