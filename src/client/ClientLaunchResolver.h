//---------------------------------------------------------------------------
// Filename: ClientLaunchResolver.h
// Author: Charles Bassani
// Description: Builds the command that starts a client
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QStringList>

#include "ClientInstaller.h"
#include "../account/PlayerSession.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Client;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ClientLaunchCommand
{
    bool isValid() const { return error.isEmpty() && !program.isEmpty(); }

    //For logs, with the token replaced
    QString redacted() const;

    QString program;
    QStringList arguments;
    QString secret;     //The token inside arguments
    QString error;
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientLaunchResolver
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    ClientLaunchResolver() = delete;

    //arg_joinAddress is "host[:port]" to join straight away, or empty.
    //Unpacks natives for versions that need it.
    static ClientLaunchCommand resolve(const Client& arg_client,
                                       const ClientInstallation& arg_installation,
                                       const PlayerSession& arg_session,
                                       const QString& arg_joinAddress = QString());
};
