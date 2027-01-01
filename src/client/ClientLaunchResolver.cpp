//---------------------------------------------------------------------------
// Filename: ClientLaunchResolver.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientLaunchResolver.h"
//---------------------------------------------------------------------------

#include "Client.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
QString ClientLaunchCommand::redacted() const { return program; }

ClientLaunchCommand ClientLaunchResolver::resolve(const Client&, const ClientInstallation&, const PlayerSession&, const QString&)
{
    ClientLaunchCommand command;
    command.error = "Not implemented";
    return command;
}
