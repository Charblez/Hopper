//---------------------------------------------------------------------------
// Filename: MavenMetadata.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "MavenMetadata.h"
//---------------------------------------------------------------------------

#include <QSet>
#include <QXmlStreamReader>

#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool MavenMetadata::versions(const QByteArray& arg_data, QStringList& arg_versions, QString& arg_error)
{
    arg_versions.clear();
    QXmlStreamReader xml(arg_data);
    while(!xml.atEnd())
    {
        xml.readNext();
        if(xml.isStartElement() && xml.name() == QStringLiteral("version"))
        {
            const QString version = xml.readElementText().trimmed();
            if(!version.isEmpty()) arg_versions.append(version);
        }
    }

    if(xml.hasError())
    {
        arg_error = "Maven metadata parse failed: " + xml.errorString();
        return false;
    }
    return true;
}

bool MavenMetadata::minecraftVersions(const QByteArray& arg_data,
                                      MinecraftVersionFn arg_minecraftVersionFor,
                                      QList<VersionInfo>& arg_versions,
                                      QString& arg_error)
{
    QStringList artifacts;
    if(!versions(arg_data, artifacts, arg_error)) return false;

    QSet<QString> seen;
    arg_versions.clear();
    for(const QString& artifact : artifacts)
    {
        const QString version = arg_minecraftVersionFor(artifact);
        if(version.isEmpty() || seen.contains(version)) continue;
        seen.insert(version);
        arg_versions.append({version, VersionUtils::guessReleaseType(version), {}});
    }

    return true;
}

QStringList MavenMetadata::artifactsTargeting(const QStringList& arg_artifacts,
                                              const QString& arg_minecraftVersion,
                                              MinecraftVersionFn arg_minecraftVersionFor)
{
    QStringList matches;
    for(const QString& artifact : arg_artifacts)
    {
        if(arg_minecraftVersionFor(artifact) == arg_minecraftVersion) matches.append(artifact);
    }
    return matches;
}
