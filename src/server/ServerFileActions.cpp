//---------------------------------------------------------------------------
// Filename: ServerFileActions.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerFileActions.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QFileInfo>
#include <QObject>

#include "../properties/ServerPropertiesFile.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ServerFileActions::signEula(const QDir& arg_serverDir, QString& arg_error)
{
    QFile eulaFile(arg_serverDir.filePath("eula.txt"));
    if(!eulaFile.open(QIODevice::WriteOnly))
    {
        arg_error = "Couldn't open EULA file for writing";
        return false;
    }

    //Writes are buffered, so a full disk only shows up when flushing
    if(eulaFile.write("eula=true") == -1 || !eulaFile.flush())
    {
        arg_error = "Couldn't write EULA file";
        return false;
    }
    return true;
}

bool ServerFileActions::resetWorld(const QDir& arg_serverDir, QString& arg_error)
{
    const QString levelName = ServerPropertiesFile::value(arg_serverDir.filePath("server.properties"),
                                                          "level-name").trimmed();
    if(levelName.isEmpty())
    {
        arg_error = QObject::tr("The world name could not be read from server.properties.");
        return false;
    }

    const QString serverPath = QDir::cleanPath(arg_serverDir.absolutePath());
    const QString worldPath = QDir::cleanPath(arg_serverDir.absoluteFilePath(levelName));
    const QString relativeWorldPath = QDir(serverPath).relativeFilePath(worldPath);
    if(relativeWorldPath.isEmpty() || relativeWorldPath == "."
       || QDir::isAbsolutePath(relativeWorldPath) || relativeWorldPath == ".."
       || relativeWorldPath.startsWith("../") || relativeWorldPath.startsWith("..\\"))
    {
        arg_error = QObject::tr("The configured world path is unsafe.");
        return false;
    }

    QDir world(worldPath);
    if(!world.exists())
    {
        arg_error = QObject::tr("No generated world was found.");
        return false;
    }

    if(!world.removeRecursively())
    {
        arg_error = QObject::tr("The world folder could not be removed.");
        return false;
    }
    return true;
}
