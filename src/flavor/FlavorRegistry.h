//---------------------------------------------------------------------------
// Filename: FlavorRegistry.h
// Author: Charles Bassani
// Description: Single place mapping flavors to their handler classes
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>

#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QObject;
class FlavorManifestHandler_Base;
class FlavorJarDownloader_Base;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FlavorRegistry
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    FlavorRegistry() = delete;

    //Flavors in the order they're offered to the user
    static QList<FlavorInfo::eFlavors> flavors();

    static FlavorManifestHandler_Base* createManifestHandler(FlavorInfo::eFlavors arg_flavor,
                                                             QObject* argp_parent = nullptr);
    static FlavorJarDownloader_Base* createJarDownloader(FlavorInfo::eFlavors arg_flavor,
                                                         QObject* argp_parent = nullptr);
};
