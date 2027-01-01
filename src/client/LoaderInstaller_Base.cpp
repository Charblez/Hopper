//---------------------------------------------------------------------------
// Filename: LoaderInstaller_Base.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LoaderInstaller_Base.h"
//---------------------------------------------------------------------------

#include "FabricLoaderInstaller.h"
#include "ForgeLoaderInstaller.h"
#include "../version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define OLDEST_FORGE_MINECRAFT "1.20.1"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString s_baseUrl;
}

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
LoaderInstaller_Base::LoaderInstaller_Base(QObject* argp_parent) : QObject(argp_parent) {}

LoaderInstaller_Base* LoaderInstaller_Base::create(FlavorInfo::eFlavors arg_flavor, QObject* argp_parent)
{
    switch(arg_flavor)
    {
        case FlavorInfo::FABRIC: return new FabricLoaderInstaller(argp_parent);
        case FlavorInfo::FORGE:
        case FlavorInfo::NEOFORGE: return new ForgeLoaderInstaller(arg_flavor, argp_parent);
        default: return nullptr;
    }
}

QString LoaderInstaller_Base::unsupportedReason(FlavorInfo::eFlavors arg_flavor, const QString& arg_gameVersion)
{
    const bool forge = arg_flavor == FlavorInfo::FORGE || arg_flavor == FlavorInfo::NEOFORGE;
    if(!forge || VersionUtils::isAtLeast(arg_gameVersion, OLDEST_FORGE_MINECRAFT)) return {};
    return tr("Hopper supports %1 clients from Minecraft %2. Choose a newer Minecraft version.")
        .arg(FlavorInfo{arg_flavor}.flavorString(), OLDEST_FORGE_MINECRAFT);
}

void LoaderInstaller_Base::setBaseUrl(const QString& arg_url) { s_baseUrl = arg_url; }

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
QString LoaderInstaller_Base::mf_baseUrl(const QString& arg_default)
{
    return s_baseUrl.isEmpty() ? arg_default : s_baseUrl;
}
