//---------------------------------------------------------------------------
// Filename: ForgeJarDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ForgeJarDownloader.h"
//---------------------------------------------------------------------------

#include "src/forge/ForgeManifestHandler.h"

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString ForgeJarDownloader::mf_mavenBaseUrl() const
{
    return ForgeManifestHandler::mavenBaseUrl();
}

QString ForgeJarDownloader::mf_latestArtifactFor(const QStringList& arg_artifacts,
                                                 const QString& arg_minecraftVersion) const
{
    return ForgeManifestHandler::artifactsFor(arg_artifacts, arg_minecraftVersion).value(0);
}
