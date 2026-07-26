//---------------------------------------------------------------------------
// Filename: ServerValidationReport.h
// Author: Charles Bassani
// Description: Contains information about server
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ServerValidationReport
{
    bool metadataPresent = false;
    bool serverJarPresent = false;
    bool eulaPresent = false;
    bool eulaSigned = false;
    bool propertiesPresent = false;
    bool worldPresent = false;
    bool hasIcon = false;
    bool valid = false;
    bool allMissing = true;
};
