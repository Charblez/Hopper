//---------------------------------------------------------------------------
// Filename: VersionManifestManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionManifestManager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QStandardPaths>

#include "src/core/Logging.h"
#include "src/network/NetworkConnectionManager.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define VANILLA_MANIFEST_API "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"
#define PAPER_MANIFEST_API "https://fill.papermc.io/v3/projects/paper"
#define PURPUR_MANIFEST_API "https://api.purpurmc.org/v2/purpur"
#define FABRIC_MANIFEST_API "https://meta.fabricmc.net/v1/versions/game"
#define SPIGOT_MANIFEST_API "https://hub.spigotmc.org/nexus/content/groups/public/org/spigotmc/spigot-api/maven-metadata.xml"
#define FORGE_MANIFEST_API "https://files.minecraftforge.net/net/minecraftforge/forge/promotions_slim.json"
#define NEOFORGE_MANIFEST_API "https://maven.neoforged.net/releases/net/neoforged/neoforge/maven-metadata.xml"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
VersionManifestManager &VersionManifestManager::instance()
{
    static VersionManifestManager instance;
    return instance;
}

//-----------------------------------------------------------------------
// Invokable Functions
//-----------------------------------------------------------------------
void VersionManifestManager::selectVersionList(FlavorInfo::eFlavors arg_flavor)
{
    if(arg_flavor == m_activeFlavor) return;
    m_activeFlavor = arg_flavor;
    m_versionListModel.selectVersionList(arg_flavor);
}


void VersionManifestManager::updateManifests()
{
    if(NetworkConnectionManager::instance().connectionState() == NetworkConnectionManager::eNetworkConnectionState::ONLINE)
    {
        mf_fetchManifests();
    }
    else
    {
        emit manifestsFetchFailed("Hopper not online");
    }
}

//-----------------------------------------------------------------------
// Public Functions
//-----------------------------------------------------------------------
void VersionManifestManager::init()
{
    m_versionListModel.selectVersionList(FlavorInfo::VANILLA);

    if(NetworkConnectionManager::instance().connectionState() != NetworkConnectionManager::eNetworkConnectionState::ONLINE)
    {
        QObject::connect(&NetworkConnectionManager::instance(), &NetworkConnectionManager::appOnline, this, [this](){
            mf_fetchManifests();
        }, Qt::SingleShotConnection);
    }
    else
    {
        mf_fetchManifests();
    }
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
VersionManifestManager::VersionManifestManager(QObject *argp_parent)
    : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void VersionManifestManager::mf_fetchManifests()
{
    vanillaHandler.updateManifest();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
VersionListModel* VersionManifestManager::versionListModel() { return &m_versionListModel; }
