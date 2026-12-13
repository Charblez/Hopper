//---------------------------------------------------------------------------
// Filename: SpigotJarDownloader.h
// Author: Charles Bassani
// Description: Builds spigot jars with BuildTools
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorJarDownloader_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class SpigotJarDownloader : public FlavorJarDownloader_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit SpigotJarDownloader(QObject* argp_parent = nullptr)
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
    void mf_runBuildTools(const QString& arg_buildToolsPath);
    QString mf_workDir() const;
};
