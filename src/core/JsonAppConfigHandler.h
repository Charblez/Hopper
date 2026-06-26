//---------------------------------------------------------------------------
// Filename: JsonAppConfigHandler.h
// Author: Charles Bassani
// Description: Handles saving and retrieving themes to and from the
//              filesystem via json objects
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QObject>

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

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static inline QString mf_configDirFilePath(const QString& arg_fileName);
    static void mf_ensureConfigDir();
};

