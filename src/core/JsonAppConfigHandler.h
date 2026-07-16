//---------------------------------------------------------------------------
// Filename: JsonAppConfigHandler.h
// Author: Charles Bassani
// Description: Handles saving and retrieving themes to and from the
//              filesystem via json objects
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>

#include "src/core/AppConfig.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JsonAppConfigHandler
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static bool loadAppConfig(AppConfig& arg_config, QString* argp_msg = nullptr);
    static bool saveAppConfig(const AppConfig& arg_config, QString* argp_msg = nullptr);
    static QString appConfigFilePath();

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static void mf_ensureConfigDir();
};

