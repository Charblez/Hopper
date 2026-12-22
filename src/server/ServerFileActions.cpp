//---------------------------------------------------------------------------
// Filename: ServerFileActions.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerFileActions.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QObject>
#include <algorithm>

#include "../core/Logging.h"
#include "../properties/ServerPropertiesFile.h"
#include "../server/JsonServerMetadataHandler.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ServerFileActions::createServerFolder(const QDir& arg_serversDir, const QString& arg_folderName, QString& arg_error)
{
    if(!arg_serversDir.exists())
    {
        if(arg_serversDir.mkpath(".")) qCWarning(SERVER) << "Servers dir missing. Recreated";
        else qCWarning(SERVER) << "Couldn't create missing servers dir:" << arg_serversDir.absolutePath();
    }

    //Names such as ".." or blanks resolve to the servers dir or its parent,
    //which cleanup and deletion would then remove. Windows also drops trailing
    //dots, so "a." would open the folder of server "a"
    const QString folderPath = QDir::cleanPath(arg_serversDir.absoluteFilePath(arg_folderName));
    if(arg_folderName.isEmpty() || arg_folderName.endsWith('.')
       || QFileInfo(folderPath).path() != QDir::cleanPath(arg_serversDir.absolutePath()))
    {
        arg_error = "Server name can't be used as a folder name";
        return false;
    }

    const QStringList servers = arg_serversDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if(servers.contains(arg_folderName, Qt::CaseInsensitive))
    {
        arg_error = "Server already exists";
        return false;
    }

    if(!arg_serversDir.mkpath(arg_folderName))
    {
        arg_error = "Couldn't create server folder";
        return false;
    }
    return true;
}

bool ServerFileActions::rename(Server& arg_server, const QString& arg_name, QString& arg_error)
{
    const QString oldName = arg_server.name();
    arg_server.setName(arg_name);
    if(!JsonServerMetadataHandler::saveMetadata(arg_server))
    {
        arg_server.setName(oldName);
        arg_error = QObject::tr("The metadata file could not be updated.");
        return false;
    }
    return true;
}

bool ServerFileActions::changeJavaSettings(Server& arg_server,
                                           const QString& arg_javaBinary,
                                           int arg_javaXms,
                                           int arg_javaXmx,
                                           const QStringList& arg_javaArgs,
                                           QString& arg_error)
{
    const QString oldBinary = arg_server.javaBinary();
    const int oldXms = arg_server.javaXms();
    const int oldXmx = arg_server.javaXmx();
    const QStringList oldArgs = arg_server.javaArgs();

    arg_server.setJavaBinary(arg_javaBinary);
    arg_server.setJavaXms(arg_javaXms);
    arg_server.setJavaXmx(arg_javaXmx);
    arg_server.setJavaArgs(arg_javaArgs);
    if(!JsonServerMetadataHandler::saveMetadata(arg_server))
    {
        arg_server.setJavaBinary(oldBinary);
        arg_server.setJavaXms(oldXms);
        arg_server.setJavaXmx(oldXmx);
        arg_server.setJavaArgs(oldArgs);
        arg_error = QObject::tr("The metadata file could not be updated.");
        return false;
    }
    return true;
}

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

bool ServerFileActions::writeIcons(const QDir& arg_serverDir, const QUrl& arg_source, QString& arg_error)
{
    //QML passes file URLs
    const QString sourcePath = arg_source.isLocalFile() ? arg_source.toLocalFile() : arg_source.toString();
    const QImage source(sourcePath);
    if(source.isNull())
    {
        arg_error = QObject::tr("The selected image could not be opened.");
        return false;
    }

    const int size = std::min(source.width(), source.height());
    const QImage square = source.copy((source.width() - size) / 2,
                                      (source.height() - size) / 2, size, size);
    const QImage minecraftIcon = square.scaled(64, 64, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if(!square.save(arg_serverDir.filePath("icon.png"), "PNG")
       || !minecraftIcon.save(arg_serverDir.filePath("server-icon.png"), "PNG"))
    {
        arg_error = QObject::tr("The new server icon could not be saved.");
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
