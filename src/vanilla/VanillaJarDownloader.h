//---------------------------------------------------------------------------
// Filename: VanillaJarDownloader.h
// Author: Charles Bassani
// Description: Downloads vanilla jar files
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorJarDownloader_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class VanillaJarDownloader : public FlavorJarDownloader_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit VanillaJarDownloader(QObject* argp_parent = nullptr);

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void mf_start() override;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_onManifestFetched(const QByteArray& arg_manifest);
    void mf_onVersionFetched(const QByteArray& arg_versionJson);
};
