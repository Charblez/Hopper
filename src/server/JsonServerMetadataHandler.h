//---------------------------------------------------------------------------
// Filename: JsonServerMetadataHandler.h
// Author: Charles Bassani
// Description: Handles storing server metadata and turning it into a Server*
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JsonServerMetadataHandler
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static bool saveMetadata(const Server& arg_server);
    static Server* loadMetadata(const QString& arg_cleanedServerName);
};

