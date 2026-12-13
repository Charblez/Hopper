//---------------------------------------------------------------------------
// Filename: NeoForgeJarDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NeoForgeJarDownloader.h"
//---------------------------------------------------------------------------

#include "src/neoforge/NeoForgeManifestHandler.h"

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString NeoForgeJarDownloader::mf_mavenBaseUrl() const
{
    return NeoForgeManifestHandler::mavenBaseUrl();
}

QString NeoForgeJarDownloader::mf_latestArtifactFor(const QStringList& arg_artifacts,
                                                    const QString& arg_minecraftVersion) const
{
    //Prefer a stable loader; new Minecraft versions may only have betas
    const QStringList loaders = NeoForgeManifestHandler::loadersFor(arg_artifacts, arg_minecraftVersion);
    for(const QString& loader : loaders)
    {
        if(!loader.contains('-')) return loader;
    }
    return loaders.value(0);
}
