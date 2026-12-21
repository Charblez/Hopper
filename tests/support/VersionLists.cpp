//---------------------------------------------------------------------------
// Filename: VersionLists.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "VersionLists.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QStringList versionsOf(const QList<VersionInfo>& infos)
{
    QStringList versions;
    for(const VersionInfo& info : infos) versions.append(info.version);
    return versions;
}
