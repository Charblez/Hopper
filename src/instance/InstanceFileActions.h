//---------------------------------------------------------------------------
// Filename: InstanceFileActions.h
// Author: Charles Bassani
// Description: Changes to the folder, name, icon and Java settings of a
//              server or client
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
class GameInstance;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
//Failures return false with a message for the user in arg_error
class InstanceFileActions
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    InstanceFileActions() = delete;

    //Fails when the folder exists or the name isn't that of a direct child
    static bool createFolder(const QDir& arg_parentDir, const QString& arg_folderName, QString& arg_error);

    //Both save the metadata file and restore the old values if that fails
    static bool rename(GameInstance& arg_instance, const QString& arg_name, QString& arg_error);
    static bool changeJavaSettings(GameInstance& arg_instance,
                                   const QString& arg_javaBinary,
                                   int arg_javaXms,
                                   int arg_javaXmx,
                                   const QStringList& arg_javaArgs,
                                   QString& arg_error);

    //Writes a square icon.png for Hopper, and for servers the 64x64
    //server-icon.png Minecraft shows
    static bool writeIcons(const GameInstance& arg_instance, const QUrl& arg_source, QString& arg_error);
};
