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
class JsonAppConfigHandler : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    JsonAppConfigHandler(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static void loadAppConfig(AppConfig& arg_config);
    static bool saveAppConfig(const AppConfig& arg_config);
};

