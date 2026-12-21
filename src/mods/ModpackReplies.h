//---------------------------------------------------------------------------
// Filename: ModpackReplies.h
// Author: Charles Bassani
// Description: Reads the API replies a modpack install waits for
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QJsonArray>
#include <QList>
#include <QString>
#include <QVariantList>

#include "ModInstallTasks.h"

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ModpackFileList
{
    QList<ModDownloadTask> downloads;
    QVariantList blocked;       //[{ name, modId, url }] the author won't let us download
    QJsonArray blockedModIds;
};

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace ModpackReplies
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Download of the newest pack version; argp_error is required and set
    //when there is none. The caller fills in its name and target
    ModDownloadTask archive(const QByteArray& arg_data, const QString& arg_source, QString* argp_error);

    //Server mods among a CurseForge pack's files; argp_ok is required
    ModpackFileList curseForgeFiles(const QByteArray& arg_data, const QString& arg_serverDir, bool* argp_ok);

    //Replaces placeholder names and links; false on a malformed reply
    bool nameBlockedFiles(const QByteArray& arg_data, QVariantList* argp_blocked);
}
