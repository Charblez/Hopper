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
    // Operator Overloads
    //-----------------------------------------------------------------------
    bool operator!=(const FlavorInfo& arg_check) const
    {
        return arg_check.flavor != flavor
               || arg_check.loaderType != loaderType;
    }

    //-----------------------------------------------------------------------
    // Public Variables
    //-----------------------------------------------------------------------
    eFlavors flavor;
    eLoaderTypes loaderType;
};
Q_DECLARE_METATYPE(FlavorInfo)
