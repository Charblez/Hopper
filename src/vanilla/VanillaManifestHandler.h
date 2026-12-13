//---------------------------------------------------------------------------
// Filename: VanillaManifestHandler.h
// Author: Charles Bassani
// Description: Parses and stores vanilla version manifest to database
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorManifestHandler_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class VanillaManifestHandler : public FlavorManifestHandler_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit VanillaManifestHandler(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    FlavorInfo::eFlavors flavor() const override;
    bool parseManifest(const QByteArray& arg_data,
                       QList<VersionInfo>& arg_versions,
                       QString& arg_error) const override;

    //Shared with flavors that build on vanilla's manifest
    static QString manifestUrl();

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    QString mf_manifestUrl() const override;
};
