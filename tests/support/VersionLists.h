//---------------------------------------------------------------------------
// Filename: VersionLists.h
// Author: Charles Bassani
// Description: Reduces version lists to names for comparison
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>
#include <QStringList>

#include "src/version/VersionInfo.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QStringList versionsOf(const QList<VersionInfo>& infos);
