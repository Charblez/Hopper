//---------------------------------------------------------------------------
// Filename: VersionManifestManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionManifestManager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QStandardPaths>

#include "src/core/Logging.h"
#include "src/network/NetworkAccessManager.h"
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
void VersionManifestManager::loadVersionManifest(FlavorInfo::eFlavors arg_flavor)
{
    //nop
}

void VersionManifestManager::updateManifests()
{
    //nop
}

//-----------------------------------------------------------------------
// Public Functions
//-----------------------------------------------------------------------
void VersionManifestManager::init()
{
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
QString VersionManifestManager::mf_manifestFilePath(const QString &arg_fileName)
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return QDir::cleanPath(base + "/manifests/" + arg_fileName);
}

void VersionManifestManager::mf_ensureManifestsDir()
{
    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    QDir manifestsDir(baseDir.filePath("manifests"));

    if(!manifestsDir.exists())
    {
        manifestsDir.mkpath(".");
        qCWarning(CORE) << "Manifests dir missing. Recreated";
    }
}

void VersionManifestManager::mf_fetchManifests()
{
    QStringList manifests = {
        "vanilla.json", "paper.json", "purpur.json", "fabric.json",
        "spigot.xml", "forge.json", "neoforge.xml"
    };

    QStringList apis = {
        VANILLA_MANIFEST_API, PAPER_MANIFEST_API, PURPUR_MANIFEST_API, FABRIC_MANIFEST_API,
        SPIGOT_MANIFEST_API, FORGE_MANIFEST_API, NEOFORGE_MANIFEST_API
    };

    QList<NetworkTicket*> tickets;

    for(int i = 0; i < manifests.length(); ++i)
    {
        QFile* p_file = new QFile(mf_manifestFilePath(manifests[i]));
        NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(apis[i], p_file);
        p_file->setParent(p_ticket);
        tickets.append(p_ticket);
    }

    NetworkBatch* p_batch = NetworkAccessManager::instance().whenAll(tickets);

    QObject::connect(p_batch, &NetworkBatch::finished, this, [this](int arg_succeeded, int arg_failed){
        qCDebug(FS) << arg_succeeded << "manifests fetched - " << arg_failed << "manifests failed";
    });

}
