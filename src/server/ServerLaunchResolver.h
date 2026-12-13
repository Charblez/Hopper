//---------------------------------------------------------------------------
// Filename: ServerLaunchResolver.h
// Author: Charles Bassani
// Description: Builds the command that launches a server, accounting for
//              flavors that don't run from server.jar
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>
#include <QStringList>

#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ServerLaunchCommand
{
    QString program;
    QStringList arguments;
    QString error;

    bool isValid() const { return error.isEmpty(); }
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerLaunchResolver
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    ServerLaunchResolver() = delete;

    //Full command: java, memory, custom args, then the launch target
    static ServerLaunchCommand resolve(const Server& arg_server);

    //Arguments that select what to run, relative to the server folder
    static QStringList targetArguments(const QDir& arg_serverDir, FlavorInfo::eFlavors arg_flavor);

    static bool hasLaunchTarget(const QDir& arg_serverDir, FlavorInfo::eFlavors arg_flavor);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    //Forge/NeoForge 1.17+ launch from a generated args file
    static QString mf_argsFile(const QDir& arg_serverDir, FlavorInfo::eFlavors arg_flavor);

    //Older forge installs produce their own runnable jar
    static QString mf_runnableJar(const QDir& arg_serverDir, FlavorInfo::eFlavors arg_flavor);
};
