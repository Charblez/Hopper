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
