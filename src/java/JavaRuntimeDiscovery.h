//---------------------------------------------------------------------------
// Filename: JavaRuntimeDiscovery.h
// Author: Charles Bassani
// Description: Finds installed java runtimes. Blocking; run off the UI thread.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>
#include <QString>

#include "../java/JavaRuntimeInfo.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JavaRuntimeDiscovery
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    JavaRuntimeDiscovery() = delete;

    //PATH default first, then JAVA_HOME and common install locations
    static QList<JavaRuntimeInfo> installedRuntimes();

    //Runs "<java> -version"; empty when it can't be run
    static QString versionOf(const QString& arg_javaBinary);

    //"1.8.0_402" -> 8, "21.0.4" -> 21, -1 when unknown
    static int majorVersionOf(const QString& arg_version);

    //Normalized path used to recognize the same runtime found twice
    static QString runtimeKey(const QString& arg_path);
};
