//---------------------------------------------------------------------------
// Filename: FabricJarDownloader.h
// Author: Charles Bassani
// Description: Downloads the fabric server launcher jar
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorJarDownloader_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FabricJarDownloader : public FlavorJarDownloader_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit FabricJarDownloader(QObject* argp_parent = nullptr)
        : FlavorJarDownloader_Base(argp_parent) {}

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void mf_start() override;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_resolveInstaller();
    void mf_downloadLauncher();
};
