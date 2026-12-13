//---------------------------------------------------------------------------
// Filename: SpigotManifestHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SpigotManifestHandler.h"
//---------------------------------------------------------------------------

#include "src/vanilla/VanillaManifestHandler.h"
#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SPIGOT_OLDEST_VERSION "1.8"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool SpigotManifestHandler::parseManifest(const QByteArray& arg_data,
                                          QList<VersionInfo>& arg_versions,
                                          QString& arg_error) const
{
    //BuildTools builds any stable release from 1.8 onward
    QList<VersionInfo> vanillaVersions;
    if(!VanillaManifestHandler().parseManifest(arg_data, vanillaVersions, arg_error)) return false;

    arg_versions.clear();
    for(const VersionInfo& info : vanillaVersions)
    {
        if(info.releaseType == VersionInfo::RELEASE
           && VersionUtils::isAtLeast(info.version, SPIGOT_OLDEST_VERSION))
            arg_versions.append(info);
    }

    return true;
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString SpigotManifestHandler::mf_manifestUrl() const
{
    return VanillaManifestHandler::manifestUrl();
}
