//---------------------------------------------------------------------------
// Filename: ServerInfo.h
// Author: Charles Bassani
// Description: Data container for server information
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>
#include <QStringList>

#include "FlavorInfo.h"
#include "VersionInfo.h"

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ServerInfo
{
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum eServerStatus
    {
        DOWN = 0,
        STARTING,
        RUNNING,
        STOPPING,
        PAUSED,
        CRASHED,
        BROKEN,
        GENERATING,
        PENDING_ACTION
    };

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    VersionInfo versionInfo;
    FlavorInfo flavorInfo;
    int javaXms;
    int javaXmx;
    QString javaBinary;
    QStringList javaArgs;
    QDir folderDir;
    eServerStatus status;
};
