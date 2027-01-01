//---------------------------------------------------------------------------
// Filename: ModpackFiles.h
// Author: Charles Bassani
// Description: Unpacks modpack archives and merges their overrides into a server;
//              safe to run off the UI thread
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <atomic>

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
    //Scratch space for modpack archives, inside the server folder
    constexpr auto TEMP_DIR_NAME = ".hopper_modpack";

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Both return what went wrong, empty on success
    QString extract(const QString& arg_archivePath,
                    const QString& arg_destDir,
                    const std::atomic_bool* argp_cancel = nullptr);

    //Override folders are applied in order, later ones win; files that can't
    //be copied don't stop the rest. Player list files are refused upfront.
    QString applyOverrides(const QString& arg_extractDir,
                           const QString& arg_serverDir,
                           const QStringList& arg_overrideDirs,
                           const std::atomic_bool* argp_cancel = nullptr);

    void removeTempDir(const QString& arg_tempDir);

    //Minecraft player lists that modpacks must never supply or overwrite
    bool isPlayerListPath(const QString& arg_relativePath);

    //Hopper's own files, server configs, player lists and Windows-unsafe names
    bool isProtectedPath(const QString& arg_relativePath);
}
