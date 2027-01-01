//---------------------------------------------------------------------------
// Filename: ModSource.h
// Author: Charles Bassani
// Description: Tells Modrinth and CurseForge content apart, and makes the
//              requests both answer
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class NetworkTicket;
class GameInstance;

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace ModSource
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    bool isCurseForge(const QString& arg_source);

    //A known source tag; anything but CurseForge's means Modrinth
    QString normalized(const QString& arg_source);

    //Name shown to the user
    QString label(const QString& arg_source);

    //Requests with whatever credentials the source needs
    NetworkTicket* fetch(const QString& arg_source, const QString& arg_url);

    //Versions of a project compatible with the instance, and one exact version
    NetworkTicket* fetchVersions(const QString& arg_source, const QString& arg_projectId, const GameInstance* argp_instance);
    NetworkTicket* fetchVersion(const QString& arg_source, const QString& arg_projectId, const QString& arg_versionId);
}
