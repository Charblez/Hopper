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
void FileSystemStager::stage()
{
    QStringList directories = {
        "config", "themes", "logs", "cache", "temp", "manifests", "database"
    };

    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));

    for(const QString& dir : directories)
    {
        if(!baseDir.mkpath(baseDir.filePath(dir)))
        {
            qCFatal(CORE) << "Couldn't create app directory: " + dir;
            return;
        }
    }
}

