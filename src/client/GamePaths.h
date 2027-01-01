//---------------------------------------------------------------------------
// Filename: GamePaths.h
// Author: Charles Bassani
// Description: Folders shared by every client: game versions, libraries,
//              assets and Java
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace GamePaths
{
    //<app data>/minecraft; everything below it can be downloaded again
    QDir root();
    QDir versions();
    QDir libraries();
    QDir assets();
    QDir runtimes();

    //Tests only: an empty path restores the default
    void setRoot(const QString& arg_path);
}
