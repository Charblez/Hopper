//---------------------------------------------------------------------------
// Filename: FlavorInfo.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FlavorInfo.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
FlavorInfo::eLoaderTypes FlavorInfo::loaderType() const
{
    switch(flavor)
    {
        case PAPER:
        case SPIGOT:
        case PURPUR:
            return eLoaderTypes::PLUGINS;
        case FABRIC:
        case FORGE:
        case NEOFORGE:
            return eLoaderTypes::MODS;
        case VANILLA:
        default:
            return eLoaderTypes::NONE;
    }
}

QString FlavorInfo::flavorString() const
{
    switch(flavor)
    {
        case PAPER: return "Paper";
        case SPIGOT: return "Spigot";
        case PURPUR: return "Purpur";
        case FABRIC: return "Fabric";
        case FORGE: return "Forge";
        case NEOFORGE: return "NeoForge";
        case VANILLA: return "Vanilla";
        default: return "";
    }
}

QString FlavorInfo::contentDirName() const
{
    switch(loaderType())
    {
        case eLoaderTypes::PLUGINS: return "plugins";
        case eLoaderTypes::MODS: return "mods";
        case eLoaderTypes::NONE:
        default: return "";
    }
}

QString FlavorInfo::secondaryName() const
{
    switch(flavor)
    {
        case PAPER:
        case PURPUR: return "Build";
        case FABRIC: return "Loader";
        case FORGE: return "Forge Version";
        case NEOFORGE: return "NeoForge Version";
        case VANILLA:
        case SPIGOT:
        default: return "";
    }
}
