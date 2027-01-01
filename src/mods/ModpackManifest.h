//---------------------------------------------------------------------------
// Filename: ModpackManifest.h
// Author: Charles Bassani
// Description: Files and override folders a modpack's manifest asks for, checked
//              against the server it goes into
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QList>
#include <QString>
#include <QStringList>

#include "ModInstallTasks.h"
#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QJsonObject;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ModpackTarget
{
    QString serverDir;
    QString gameVersion;
    FlavorInfo flavorInfo;
};

struct ModpackManifest
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    static QStringList modrinthAllowedHosts();
    static QStringList curseForgeAllowedHosts();
    static QStringList defaultAllowedDownloadHosts();

    //HTTPS only, no credentials, default port, exact host match.
    //Empty arg_allowedHosts uses defaultAllowedDownloadHosts().
    static bool isAllowedDownloadUrl(const QString& arg_url, const QStringList& arg_allowedHosts = {});

    //Packs for another game version or loader, or with unsafe paths, only
    //carry an error. Empty arg_allowedHosts uses modrinthAllowedHosts().
    static ModpackManifest fromModrinthIndex(const QJsonObject& arg_index,
                                             const ModpackTarget& arg_target,
                                             const QStringList& arg_allowedHosts = {});
    static ModpackManifest fromCurseForgeManifest(const QJsonObject& arg_manifest, const ModpackTarget& arg_target);

    //Loader a pack must match, empty for flavors packs can't be installed on
    static QString loaderName(const FlavorInfo& arg_info);

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QString error;                  //Why the pack can't be installed, empty when it can
    QList<ModDownloadTask> downloads;
    QStringList skipped;            //One message per file left out
    QStringList overrideDirs;       //Applied in order, later ones win
    QJsonArray curseForgeFileIds;   //CurseForge only names files by id
};
