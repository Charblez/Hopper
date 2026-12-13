//---------------------------------------------------------------------------
// Filename: ServerValidator.h
// Author: Charles Bassani
// Description: Validates server folder
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

#include "src/flavor/FlavorInfo.h"
#include "src/server/ServerValidationReport.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerValidator
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static ServerValidationReport validate(QString arg_cleanedServerName,
                                           FlavorInfo::eFlavors arg_flavor = FlavorInfo::VANILLA);
};

