//---------------------------------------------------------------------------
// Filename: ModpackFiles.h
// Author: Charles Bassani
// Description: Unpacks modpack archives and merges their overrides into a instance;
//              safe to run off the UI thread
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace ModpackFiles
{
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    //Scratch space for modpack archives, inside the instance folder
    constexpr auto TEMP_DIR_NAME = ".hopper_modpack";

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Both return what went wrong, empty on success
    QString extract(const QString& arg_archivePath, const QString& arg_destDir);

    //Override folders are applied in order, later ones win; files that can't
    //be copied don't stop the rest
    QString applyOverrides(const QString& arg_extractDir,
                           const QString& arg_instanceDir,
                           const QStringList& arg_overrideDirs);

    void removeTempDir(const QString& arg_tempDir);

    //Hopper's own files, which a pack must never overwrite
    bool isProtectedPath(const QString& arg_relativePath);
}
