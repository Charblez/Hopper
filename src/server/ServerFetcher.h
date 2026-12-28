//---------------------------------------------------------------------------
// Filename: ServerFetcher.h
// Author: Charles Bassani
// Description: Loads the servers found in the servers folder
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerFetcher
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //The caller owns the list and its servers
    static QList<Server*>* fetchServers();
};
