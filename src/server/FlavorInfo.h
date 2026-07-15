//---------------------------------------------------------------------------
// Filename: FlavorInfo.h
// Author: Charles Bassani
// Description: Data container on mc flavors
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <qqml.h>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct FlavorInfo
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_GADGET
    Q_PROPERTY(eFlavors flavor MEMBER flavor CONSTANT)
    Q_PROPERTY(eLoaderTypes loaderType MEMBER loaderType CONSTANT)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum eFlavors
    {
        VANILLA = 0,
        PAPER,
        SPIGOT,
        PURPUR,
        FABRIC,
        FORGE,
        NEOFORGE
    };

    enum class eLoaderTypes
    {
        NONE = 0,
        MODS,
        PLUGINS
    };
    Q_ENUM(eLoaderTypes)


    //-----------------------------------------------------------------------
    // Public Variables
    //-----------------------------------------------------------------------
    eFlavors flavor;
    eLoaderTypes loaderType;
};
Q_DECLARE_METATYPE(FlavorInfo)
