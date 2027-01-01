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
#include <QSet>
#include <algorithm>

#include "../core/Logging.h"
#include "../properties/ServerPropertiesFile.h"
#include "../server/JsonServerMetadataHandler.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    bool sf_isReservedWindowsName(const QString& arg_name)
    {
        const qsizetype dot = arg_name.indexOf('.');
        QString stem = (dot >= 0 ? arg_name.left(dot) : arg_name).toLower();
        while(stem.endsWith(' ')) stem.chop(1);
        static const QSet<QString> reserved = {
            "con", "prn", "aux", "nul",
            "com1", "com2", "com3", "com4", "com5", "com6", "com7", "com8", "com9",
            "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9"
        };
        return reserved.contains(stem);
    }

    bool sf_isProtectedServerFolder(const QString& arg_name)
    {
        static const QSet<QString> protectedFolders = {
            "plugins", "mods", "config", "defaultconfigs", "logs",
            "libraries", "versions", "cache", "crash-reports", "debug",
            "bundler", "backups", "scripts", "kubejs", "local",
            "essential", ".fabric", ".mixin.out", ".hopper_modpack",
            "meta-inf", "server-resource-packs"
        };
        return protectedFolders.contains(arg_name.toLower());
    }

    bool sf_isSafeWorldName(const QString& arg_levelName)
    {
        if(arg_levelName.isEmpty() || QDir::isAbsolutePath(arg_levelName)) return false;
        if(arg_levelName.endsWith('.') || arg_levelName.endsWith(' ')) return false;

        for(const QChar ch : arg_levelName)
        {
            const ushort code = ch.unicode();
            if(code < 0x20 || ch == '/' || ch == '\\' || ch == ':' || ch == '<'
               || ch == '>' || ch == '"' || ch == '|' || ch == '?' || ch == '*')
                return false;
        }

        QString normalized = arg_levelName;
        while(normalized.endsWith('.') || normalized.endsWith(' ')) normalized.chop(1);
        if(normalized.isEmpty() || normalized == "." || normalized == "..") return false;
        if(sf_isReservedWindowsName(normalized) || sf_isProtectedServerFolder(normalized)) return false;
        return true;
    }

    bool sf_isSamePath(const QString& arg_left, const QString& arg_right)
    {
#ifdef Q_OS_WIN
        return QDir::cleanPath(arg_left).compare(QDir::cleanPath(arg_right), Qt::CaseInsensitive) == 0;
#else
        return QDir::cleanPath(arg_left) == QDir::cleanPath(arg_right);
#endif
    }
}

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
    for(const QString& existingName : servers)
    {
        if(existingName.compare(arg_folderName, Qt::CaseInsensitive) != 0) continue;

        QDir existingDir(arg_serversDir.filePath(existingName));
        if(existingDir.exists(INCOMPLETE_MARKER) && !existingDir.exists("metadata.json"))
        {
            if(existingDir.removeRecursively())
            {
                qCWarning(SERVER) << "Removed incomplete server folder before recreating:" << existingName;
                break;
            }
            arg_error = "Previous incomplete server folder could not be removed";
            return false;
        }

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

void ServerFileActions::removeOrMarkIncomplete(const QDir& arg_serverDir, const QString& arg_serverName)
{
    QDir dir(arg_serverDir);
    if(dir.removeRecursively()) return;

    qCWarning(SERVER) << "Failed to cleanup server folder for" << arg_serverName << "- marking incomplete";
    if(!arg_serverDir.exists()) return;
    QFile marker(arg_serverDir.filePath(INCOMPLETE_MARKER));
    if(!marker.open(QIODevice::WriteOnly | QIODevice::Truncate))
        qCWarning(SERVER) << "Failed to write incomplete marker for" << arg_serverName << ":" << marker.errorString();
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

    if(!sf_isSafeWorldName(levelName))
    {
        arg_error = QObject::tr("The configured world name is unsafe.");
        return false;
    }

    const QString serverPath = QDir::cleanPath(arg_serverDir.absolutePath());
    const QString canonicalServer = QFileInfo(serverPath).canonicalFilePath();
    if(canonicalServer.isEmpty())
    {
        arg_error = QObject::tr("The server folder could not be resolved.");
        return false;
    }

    //Validate all targets (including Paper/Spigot Nether and End folders) before deleting anything
    const QStringList candidates = {levelName, levelName + "_nether", levelName + "_the_end"};
    QStringList toRemove;
    for(const QString& candidate : candidates)
    {
        if(!sf_isSafeWorldName(candidate))
        {
            arg_error = QObject::tr("The configured world path is unsafe.");
            return false;
        }

        const QString worldPath = QDir::cleanPath(arg_serverDir.absoluteFilePath(candidate));
        if(QDir(serverPath).relativeFilePath(worldPath) != candidate)
        {
            arg_error = QObject::tr("The configured world path is unsafe.");
            return false;
        }

        const QFileInfo info(worldPath);
        if(info.isSymLink())
        {
            arg_error = QObject::tr("The configured world path is unsafe.");
            return false;
        }
        if(!info.exists()) continue;
        if(!info.isDir() || !sf_isSamePath(QFileInfo(info.canonicalFilePath()).path(), canonicalServer))
        {
            arg_error = QObject::tr("The configured world path is unsafe.");
            return false;
        }

        toRemove.append(candidate);
    }

    if(toRemove.isEmpty())
    {
        arg_error = QObject::tr("No generated world was found.");
        return false;
    }

    for(const QString& candidate : std::as_const(toRemove))
    {
        if(!QDir(arg_serverDir.absoluteFilePath(candidate)).removeRecursively())
        {
            arg_error = QObject::tr("The world folder \"%1\" could not be removed.").arg(candidate);
            return false;
        }
    }
    return true;
}
