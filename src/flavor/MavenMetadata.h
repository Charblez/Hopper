//---------------------------------------------------------------------------
// Filename: MavenMetadata.h
// Author: Charles Bassani
// Description: Reads artifact versions from a maven-metadata.xml document
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

#include "../version/VersionInfo.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace MavenMetadata
{
    //Finds the Minecraft version an artifact targets, empty when it has none
    using MinecraftVersionFn = QString (*)(const QString& arg_artifact);

    //Returns false and sets arg_error when the document can't be parsed
    bool versions(const QByteArray& arg_data, QStringList& arg_versions, QString& arg_error);

    //Unique Minecraft versions targeted by the document's artifacts
    bool minecraftVersions(const QByteArray& arg_data,
                           MinecraftVersionFn arg_minecraftVersionFor,
                           QList<VersionInfo>& arg_versions,
                           QString& arg_error);

    //Artifacts targeting the Minecraft version, in document order
    QStringList artifactsTargeting(const QStringList& arg_artifacts,
                                   const QString& arg_minecraftVersion,
                                   MinecraftVersionFn arg_minecraftVersionFor);
}
