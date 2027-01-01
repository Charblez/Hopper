//---------------------------------------------------------------------------
// Filename: ModpackFiles.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModpackFiles.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

#include "ModSidecar.h"
#include "ZipArchive.h"
#include "../core/Logging.h"
#include "../players/PlayerHistory.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    //Moves every file under arg_sourceDir into arg_destDir, overwriting
    bool mf_mergeDirectory(const QString& arg_sourceDir, const QString& arg_destDir, QString* argp_error)
    {
        bool ok = true;
        const QDir sourceDir(arg_sourceDir);
        QDirIterator it(arg_sourceDir, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while(it.hasNext())
        {
            const QString filePath = it.next();
            const QString relative = sourceDir.relativeFilePath(filePath);
            const QString target = ZipArchive::safeJoin(arg_destDir, relative);
            if(ModpackFiles::isProtectedPath(relative)) continue;
            if(target.isEmpty())
            {
                qCWarning(FS) << "Skipped modpack override with an unsafe path:" << relative;
                continue;
            }

            //Rename is instant on the same drive; copy covers the rest
            QDir().mkpath(QFileInfo(target).absolutePath());
            QFile::remove(target);
            if(!QFile::rename(filePath, target) && !QFile::copy(filePath, target))
            {
                if(ok && argp_error) *argp_error = relative;
                ok = false;
            }
        }
        return ok;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString ModpackFiles::extract(const QString& arg_archivePath, const QString& arg_destDir)
{
    ZipArchive archive(arg_archivePath);
    QString error;
    if(archive.open(&error) && archive.extractAll(arg_destDir, &error)) return {};
    return error.isEmpty() ? QObject::tr("Couldn't read the modpack archive") : error;
}

QString ModpackFiles::applyOverrides(const QString& arg_extractDir,
                                     const QString& arg_instanceDir,
                                     const QStringList& arg_overrideDirs)
{
    QString firstError;
    for(const QString& dirName : arg_overrideDirs)
    {
        const QString sourceDir = ZipArchive::safeJoin(arg_extractDir, dirName);
        if(sourceDir.isEmpty() || !QFileInfo(sourceDir).isDir()) continue;

        QString error;
        if(!mf_mergeDirectory(sourceDir, arg_instanceDir, &error) && firstError.isEmpty()) firstError = error;
    }
    return firstError;
}

void ModpackFiles::removeTempDir(const QString& arg_tempDir)
{
    if(!QDir(arg_tempDir).removeRecursively())
        qCWarning(FS) << "Couldn't remove the modpack scratch folder" << arg_tempDir;
}

bool ModpackFiles::isProtectedPath(const QString& arg_relativePath)
{
    //Separators first, so cleaning sees the same path that safeJoin writes to
    QString path = arg_relativePath;
    path.replace('\\', '/');
    path = QDir::cleanPath(path);

    return path.compare("metadata.json", Qt::CaseInsensitive) == 0
           || path.compare(QString::fromLatin1(PlayerHistory::FILE_NAME), Qt::CaseInsensitive) == 0
           || path.startsWith(QString::fromLatin1(TEMP_DIR_NAME) + '/', Qt::CaseInsensitive)
           || QFileInfo(path).fileName().compare(QString::fromLatin1(ModSidecar::FILE_NAME), Qt::CaseInsensitive) == 0;
}
