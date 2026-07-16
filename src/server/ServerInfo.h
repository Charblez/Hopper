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

#include "src/flavor/FlavorInfo.h"
#include "src/server/VersionInfo.h"

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ServerInfo
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_GADGET
    Q_PROPERTY(VersionInfo versionInfo MEMBER versionInfo CONSTANT)
    Q_PROPERTY(FlavorInfo flavorInfo MEMBER flavorInfo CONSTANT)
    Q_PROPERTY(QString loaderVersion MEMBER loaderVersion CONSTANT)
    Q_PROPERTY(int javaXms MEMBER javaXms CONSTANT)
    Q_PROPERTY(int javaXmx MEMBER javaXmx CONSTANT)
    Q_PROPERTY(QString javaBinary MEMBER javaBinary CONSTANT)
    Q_PROPERTY(QStringList javaArgs MEMBER javaArgs CONSTANT)
    Q_PROPERTY(QDir folderDir MEMBER folderDir CONSTANT)
    Q_PROPERTY(eServerStatus status MEMBER status CONSTANT)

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
Q_DECLARE_METATYPE(ServerInfo)
