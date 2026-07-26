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
    Q_PROPERTY(int build MEMBER build CONSTANT)
    Q_PROPERTY(QString loader MEMBER loader CONSTANT)
    Q_PROPERTY(QString installer MEMBER installer CONSTANT)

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
    bool operator==(const FlavorInfo& arg_check) const
    {
        return arg_check.flavor == flavor
               && arg_check.loaderType == loaderType
               && arg_check.build == build
               && arg_check.loader == loader
               && arg_check.installer == installer;
    }

    bool operator!=(const FlavorInfo& arg_check) const
    {
        return arg_check.flavor != flavor
               || arg_check.loaderType != loaderType
               || arg_check.build != build
               || arg_check.loader != loader
               || arg_check.installer != installer;
    }

    //-----------------------------------------------------------------------
    // Public Variables
    //-----------------------------------------------------------------------
    eFlavors flavor;
    eLoaderTypes loaderType;
    int build = -1;
    QString loader = "";
    QString installer = "";
};
Q_DECLARE_METATYPE(FlavorInfo)
