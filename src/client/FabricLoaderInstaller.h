//---------------------------------------------------------------------------
// Filename: FabricLoaderInstaller.h
// Author: Charles Bassani
// Description: Gets the launch profile Fabric publishes for a game and
//              loader version
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "SteppedLoaderInstaller_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FabricLoaderInstaller : public SteppedLoaderInstaller_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit FabricLoaderInstaller(QObject* argp_parent = nullptr);

protected:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void mf_start() override;
    QString mf_folderName(const QString& arg_loaderVersion) const override;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_findLoader();
    void mf_fetchProfile();
    QString mf_loaderUrl() const;
};
