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
#include <qqml.h>

#include "FlavorInfo.h"
#include "VersionInfo.h"

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ServerInfo
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_GADGET

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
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
    Q_ENUM(eServerStatus)

    //-----------------------------------------------------------------------
    // Public Variables
    //-----------------------------------------------------------------------
    VersionInfo versionInfo;
    FlavorInfo flavorInfo;
    QString loaderVersion;
    int javaXms;
    int javaXmx;
    QString javaBinary;
    QStringList javaArgs;
    QDir folderDir;
    eServerStatus status;
};
