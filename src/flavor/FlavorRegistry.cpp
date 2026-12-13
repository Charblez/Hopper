//---------------------------------------------------------------------------
// Filename: FlavorRegistry.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FlavorRegistry.h"
//---------------------------------------------------------------------------

#include "src/vanilla/VanillaManifestHandler.h"
#include "src/vanilla/VanillaJarDownloader.h"
#include "src/paper/PaperManifestHandler.h"
#include "src/paper/PaperJarDownloader.h"
#include "src/purpur/PurpurManifestHandler.h"
#include "src/purpur/PurpurJarDownloader.h"
#include "src/spigot/SpigotManifestHandler.h"
#include "src/spigot/SpigotJarDownloader.h"
#include "src/fabric/FabricManifestHandler.h"
#include "src/fabric/FabricJarDownloader.h"
#include "src/forge/ForgeManifestHandler.h"
#include "src/forge/ForgeJarDownloader.h"
#include "src/neoforge/NeoForgeManifestHandler.h"
#include "src/neoforge/NeoForgeJarDownloader.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QList<FlavorInfo::eFlavors> FlavorRegistry::flavors()
{
    return {FlavorInfo::VANILLA, FlavorInfo::PAPER, FlavorInfo::PURPUR, FlavorInfo::SPIGOT,
            FlavorInfo::FABRIC, FlavorInfo::FORGE, FlavorInfo::NEOFORGE};
}

FlavorManifestHandler_Base* FlavorRegistry::createManifestHandler(FlavorInfo::eFlavors arg_flavor,
                                                                  QObject* argp_parent)
{
    switch(arg_flavor)
    {
        case FlavorInfo::VANILLA: return new VanillaManifestHandler(argp_parent);
        case FlavorInfo::PAPER: return new PaperManifestHandler(argp_parent);
        case FlavorInfo::PURPUR: return new PurpurManifestHandler(argp_parent);
        case FlavorInfo::SPIGOT: return new SpigotManifestHandler(argp_parent);
        case FlavorInfo::FABRIC: return new FabricManifestHandler(argp_parent);
        case FlavorInfo::FORGE: return new ForgeManifestHandler(argp_parent);
        case FlavorInfo::NEOFORGE: return new NeoForgeManifestHandler(argp_parent);
    }
    return nullptr;
}

FlavorJarDownloader_Base* FlavorRegistry::createJarDownloader(FlavorInfo::eFlavors arg_flavor,
                                                              QObject* argp_parent)
{
    switch(arg_flavor)
    {
        case FlavorInfo::VANILLA: return new VanillaJarDownloader(argp_parent);
        case FlavorInfo::PAPER: return new PaperJarDownloader(argp_parent);
        case FlavorInfo::PURPUR: return new PurpurJarDownloader(argp_parent);
        case FlavorInfo::SPIGOT: return new SpigotJarDownloader(argp_parent);
        case FlavorInfo::FABRIC: return new FabricJarDownloader(argp_parent);
        case FlavorInfo::FORGE: return new ForgeJarDownloader(argp_parent);
        case FlavorInfo::NEOFORGE: return new NeoForgeJarDownloader(argp_parent);
    }
    return nullptr;
}
