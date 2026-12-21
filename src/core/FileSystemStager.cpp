//---------------------------------------------------------------------------
// Filename: FileSystemStager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FileSystemStager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QStandardPaths>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool FileSystemStager::stage()
{
    QStringList directories = {
        "settings", "themes", "logs", "cache", "temp", "database"
    };

    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));

    for(const QString& dir : directories)
    {
        if(!baseDir.mkpath(baseDir.filePath(dir)))
        {
            qCCritical(CORE) << "Couldn't create app directory: " + dir;
            return false;
        }
    }
    return true;
}

QString FileSystemStager::directoryPath(const QString& arg_name)
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)).filePath(arg_name);
}

bool FileSystemStager::ensureDirectory(const QString& arg_name)
{
    const QString path = directoryPath(arg_name);
    if(QDir(path).exists()) return true;

    if(!QDir().mkpath(path))
    {
        qCCritical(FS) << "Couldn't recreate missing folder" << path;
        return false;
    }

    qCWarning(FS) << "Recreated missing folder" << path;
    return true;
}
