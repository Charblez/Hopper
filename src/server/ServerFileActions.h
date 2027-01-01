//---------------------------------------------------------------------------
// Filename: ServerFileActions.h
// Author: Charles Bassani
// Description: Changes to the files inside a server folder
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>
#include <QStringList>
#include <QUrl>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
//Failures return false with a message for the user in arg_error
class ServerFileActions
{
public:
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr const char* INCOMPLETE_MARKER = ".hopper-incomplete";

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    ServerFileActions() = delete;

    //Fails when the folder exists or the name isn't that of a direct child
    static bool createServerFolder(const QDir& arg_serversDir, const QString& arg_folderName, QString& arg_error);

    //Removes a partially created server folder, or marks it so a retry can reclaim it
    static void removeOrMarkIncomplete(const QDir& arg_serverDir, const QString& arg_serverName);

    //Both save the metadata file and restore the server's values if that fails
    static bool rename(Server& arg_server, const QString& arg_name, QString& arg_error);
    static bool changeJavaSettings(Server& arg_server,
                                   const QString& arg_javaBinary,
                                   int arg_javaXms,
                                   int arg_javaXmx,
                                   const QStringList& arg_javaArgs,
                                   QString& arg_error);

    static bool signEula(const QDir& arg_serverDir, QString& arg_error);

    //Writes a square icon.png for Hopper and the 64x64 server-icon.png Minecraft shows
    static bool writeIcons(const QDir& arg_serverDir, const QUrl& arg_source, QString& arg_error);

    //Removes the folder named by level-name, which must be inside the server folder
    static bool resetWorld(const QDir& arg_serverDir, QString& arg_error);
};
