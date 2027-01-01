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
#include <QSet>

#include "ModSidecar.h"
#include "ZipArchive.h"
#include "../core/Logging.h"
#include "../players/PlayerHistory.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString mf_stripTrailingDotsAndSpaces(QString arg_name)
    {
        while(!arg_name.isEmpty() && (arg_name.endsWith('.') || arg_name.endsWith(' ')))
            arg_name.chop(1);
        return arg_name;
    }

    QString mf_normalizeSegment(const QString& arg_segment)
    {
        return mf_stripTrailingDotsAndSpaces(arg_segment).toLower();
    }

    bool mf_isWindowsReservedName(const QString& arg_segment)
    {
        const QString cleaned = mf_stripTrailingDotsAndSpaces(arg_segment);
        const qsizetype dot = cleaned.indexOf('.');
        const QString stem = mf_stripTrailingDotsAndSpaces(dot >= 0 ? cleaned.left(dot) : cleaned).toUpper();
        if(stem == QLatin1String("CON") || stem == QLatin1String("PRN")
           || stem == QLatin1String("AUX") || stem == QLatin1String("NUL"))
            return true;
        if(stem.size() == 4 && (stem.startsWith(QLatin1String("COM")) || stem.startsWith(QLatin1String("LPT"))))
        {
            const QChar digit = stem.at(3);
            return digit >= QLatin1Char('1') && digit <= QLatin1Char('9');
        }
        return false;
    }

    struct NormalizedPath
    {
        QStringList segments;
        bool unsafe = false;
    };

    NormalizedPath mf_normalizePath(const QString& arg_relativePath)
    {
        NormalizedPath result;
        QString path = arg_relativePath;
        path.replace('\\', '/');

        const QStringList rawSegments = path.split('/', Qt::SkipEmptyParts);
        for(const QString& raw : rawSegments)
        {
            if(raw.contains(QChar('\0')) || raw.contains(':') || mf_isWindowsReservedName(raw))
            {
                result.unsafe = true;
                return result;
            }
            if(raw == QLatin1String(".")) continue;
            if(raw == QLatin1String(".."))
            {
                if(result.segments.isEmpty())
                {
                    result.unsafe = true;
                    return result;
                }
                result.segments.removeLast();
                continue;
            }

            const QString normalized = mf_normalizeSegment(raw);
            if(normalized.isEmpty() || normalized == QLatin1String(".") || normalized == QLatin1String(".."))
            {
                result.unsafe = true;
                return result;
            }
            result.segments.append(normalized);
        }
        return result;
    }

    const QSet<QString>& mf_playerListNames()
    {
        static const QSet<QString> names = {
            QStringLiteral("ops.json"),
            QStringLiteral("whitelist.json"),
            QStringLiteral("banned-players.json"),
            QStringLiteral("banned-ips.json"),
            QStringLiteral("usercache.json")
        };
        return names;
    }

    bool mf_isRootProtectedName(const QString& arg_normalizedName)
    {
        if(mf_playerListNames().contains(arg_normalizedName)) return true;

        return arg_normalizedName == QStringLiteral("metadata.json")
               || arg_normalizedName == QString::fromLatin1(PlayerHistory::FILE_NAME).toLower()
               || arg_normalizedName == QString::fromLatin1(ModpackFiles::TEMP_DIR_NAME).toLower()
               || arg_normalizedName == QStringLiteral("eula.txt")
               || arg_normalizedName == QStringLiteral("server.properties");
    }

    bool mf_isCancelled(const std::atomic_bool* argp_cancel)
    {
        return argp_cancel && argp_cancel->load(std::memory_order_relaxed);
    }

    //Moves every file under arg_sourceDir into arg_destDir, overwriting
    bool mf_mergeDirectory(const QString& arg_sourceDir,
                           const QString& arg_destDir,
                           QString* argp_error,
                           const std::atomic_bool* argp_cancel)
    {
        bool ok = true;
        const QDir sourceDir(arg_sourceDir);
        QDirIterator it(arg_sourceDir, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while(it.hasNext())
        {
            if(mf_isCancelled(argp_cancel))
            {
                if(argp_error) *argp_error = QObject::tr("Cancelled");
                return false;
            }
            const QString filePath = it.next();
            const QString relative = sourceDir.relativeFilePath(filePath);
            if(ModpackFiles::isProtectedPath(relative))
            {
                qCWarning(FS) << "Skipped protected modpack override:" << relative;
                continue;
            }
            const QString target = ZipArchive::safeJoin(arg_destDir, relative);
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

    QString mf_findPlayerListOverride(const QString& arg_extractDir, const QStringList& arg_overrideDirs)
    {
        for(const QString& dirName : arg_overrideDirs)
        {
            const QString sourceDir = ZipArchive::safeJoin(arg_extractDir, dirName);
            if(sourceDir.isEmpty() || !QFileInfo(sourceDir).isDir()) continue;

            const QDir dir(sourceDir);
            QDirIterator it(sourceDir, QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
            while(it.hasNext())
            {
                const QString relative = dir.relativeFilePath(it.next());
                if(ModpackFiles::isPlayerListPath(relative)) return relative;
            }
        }
        return {};
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString ModpackFiles::extract(const QString& arg_archivePath,
                              const QString& arg_destDir,
                              const std::atomic_bool* argp_cancel)
{
    ZipArchive archive(arg_archivePath);
    QString error;
    if(!archive.open(&error))
        return error.isEmpty() ? QObject::tr("Couldn't read the modpack archive") : error;

    //Refuse unsafe Windows names and player list files before extracting anything
    for(const ZipArchive::Entry& entry : archive.entries())
    {
        if(mf_isCancelled(argp_cancel)) return QObject::tr("Cancelled");
        const NormalizedPath normalized = mf_normalizePath(entry.name);
        if(normalized.unsafe)
            return QObject::tr("The archive contains an unsafe path: %1").arg(entry.name);
        if((normalized.segments.size() == 1 || normalized.segments.size() == 2)
           && mf_playerListNames().contains(normalized.segments.last()))
            return QObject::tr("The archive contains a disallowed player list file: %1").arg(entry.name);
    }

    if(archive.extractAll(arg_destDir, &error, argp_cancel)) return {};
    return error.isEmpty() ? QObject::tr("Couldn't read the modpack archive") : error;
}

QString ModpackFiles::applyOverrides(const QString& arg_extractDir,
                                     const QString& arg_serverDir,
                                     const QStringList& arg_overrideDirs,
                                     const std::atomic_bool* argp_cancel)
{
    if(mf_isCancelled(argp_cancel)) return QObject::tr("Cancelled");

    const QString refused = mf_findPlayerListOverride(arg_extractDir, arg_overrideDirs);
    if(!refused.isEmpty())
    {
        qCWarning(FS) << "Refused modpack player list override:" << refused;
        return QObject::tr("The modpack contains a disallowed player list file: %1").arg(refused);
    }

    QString firstError;
    for(const QString& dirName : arg_overrideDirs)
    {
        if(mf_isCancelled(argp_cancel)) return QObject::tr("Cancelled");
        const QString sourceDir = ZipArchive::safeJoin(arg_extractDir, dirName);
        if(sourceDir.isEmpty() || !QFileInfo(sourceDir).isDir()) continue;

        QString error;
        if(!mf_mergeDirectory(sourceDir, arg_serverDir, &error, argp_cancel) && firstError.isEmpty())
            firstError = error;
    }
    return firstError;
}

void ModpackFiles::removeTempDir(const QString& arg_tempDir)
{
    if(!QDir(arg_tempDir).removeRecursively())
        qCWarning(FS) << "Couldn't remove the modpack scratch folder" << arg_tempDir;
}

bool ModpackFiles::isPlayerListPath(const QString& arg_relativePath)
{
    const NormalizedPath normalized = mf_normalizePath(arg_relativePath);
    if(!normalized.unsafe)
        return normalized.segments.size() == 1 && mf_playerListNames().contains(normalized.segments.first());

    //Also catch ADS variants such as "ops.json::$DATA"
    QString path = arg_relativePath;
    path.replace('\\', '/');
    const QStringList rawSegments = path.split('/', Qt::SkipEmptyParts);
    if(rawSegments.size() != 1) return false;
    return mf_playerListNames().contains(mf_normalizeSegment(rawSegments.first().section(':', 0, 0)));
}

bool ModpackFiles::isProtectedPath(const QString& arg_relativePath)
{
    const NormalizedPath normalized = mf_normalizePath(arg_relativePath);
    if(normalized.unsafe || normalized.segments.isEmpty()) return true;

    if(mf_isRootProtectedName(normalized.segments.first())) return true;
    return normalized.segments.last() == QString::fromLatin1(ModSidecar::FILE_NAME).toLower();
}
