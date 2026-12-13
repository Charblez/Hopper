//---------------------------------------------------------------------------
// Filename: SpigotManifestHandler.h
// Author: Charles Bassani
// Description: Stores the versions BuildTools can build for spigot
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorManifestHandler_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class SpigotManifestHandler : public FlavorManifestHandler_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit SpigotManifestHandler(QObject* argp_parent = nullptr)
        : FlavorManifestHandler_Base(argp_parent) {}

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    FlavorInfo::eFlavors flavor() const override { return FlavorInfo::SPIGOT; }
    bool parseManifest(const QByteArray& arg_data,
                       QList<VersionInfo>& arg_versions,
                       QString& arg_error) const override;

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    QString mf_manifestUrl() const override;
};
