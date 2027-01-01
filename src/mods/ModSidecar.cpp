//---------------------------------------------------------------------------
// Filename: ModSidecar.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModSidecar.h"
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>

#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    void mf_setError(QString* argp_error, const QString& arg_message)
    {
        if(argp_error) *argp_error = arg_message;
    }

    QString mf_backupCorruptFile(const QString& arg_filePath, const QByteArray& arg_raw)
    {
        const QFileInfo info(arg_filePath);
        const QDir dir = info.dir();
        const QString prefix = info.fileName() + QStringLiteral(".corrupt-");

        //Reuse an existing backup with identical contents so repeated writes don't spam files
        const QStringList existing = dir.entryList({prefix + '*'}, QDir::Files | QDir::Hidden);
        for(const QString& name : existing)
        {
            QFile candidate(dir.absoluteFilePath(name));
            if(candidate.size() == arg_raw.size() && candidate.open(QIODevice::ReadOnly)
               && candidate.readAll() == arg_raw)
                return candidate.fileName();
        }

        const QString stamp = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss"));
        QString backupPath = dir.absoluteFilePath(prefix + stamp);
        for(int suffix = 1; QFileInfo::exists(backupPath); ++suffix)
            backupPath = dir.absoluteFilePath(prefix + stamp + '-' + QString::number(suffix));

        if(!QFile::copy(arg_filePath, backupPath))
        {
            qCWarning(FS) << "Couldn't back up corrupt mod metadata" << arg_filePath << "to" << backupPath;
            return {};
        }

        return backupPath;
    }

    QString mf_refusalMessage(const ModSidecar::ReadResult& arg_read, const QString& arg_filePath)
    {
        if(!arg_read.backupPath.isEmpty())
        {
            return QObject::tr("Refusing to overwrite corrupt mod metadata in %1 (backup saved to %2)")
                .arg(arg_filePath, arg_read.backupPath);
        }
        return QObject::tr("Refusing to overwrite unreadable mod metadata in %1: %2")
            .arg(arg_filePath, arg_read.error);
    }

    bool mf_writePayload(const QString& arg_contentDir, const QJsonObject& arg_files, QString* argp_error)
    {
        if(!QDir().mkpath(arg_contentDir))
        {
            mf_setError(argp_error, QObject::tr("Couldn't create %1").arg(arg_contentDir));
            return false;
        }

        QJsonObject root;
        root["files"] = arg_files;
        const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);

        QSaveFile file(ModSidecar::path(arg_contentDir));
        if(!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            mf_setError(argp_error, file.errorString());
            return false;
        }

        if(file.write(payload) != payload.size() || !file.commit())
        {
            mf_setError(argp_error, file.errorString());
            file.cancelWriting();
            return false;
        }
        return true;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString ModSidecar::baseFileName(const QString& arg_fileName)
{
    const QString suffix = QString::fromLatin1(DISABLED_SUFFIX);
    return arg_fileName.endsWith(suffix) ? arg_fileName.left(arg_fileName.size() - suffix.size())
                                         : arg_fileName;
}

QString ModSidecar::path(const QString& arg_contentDir)
{
    return QDir(arg_contentDir).absoluteFilePath(QString::fromLatin1(FILE_NAME));
}

ModSidecar::ReadResult ModSidecar::readChecked(const QString& arg_contentDir, bool arg_backupIfCorrupt)
{
    ReadResult result;
    if(arg_contentDir.isEmpty())
    {
        result.status = eReadStatus::MISSING;
        return result;
    }

    const QString filePath = path(arg_contentDir);
    QFile file(filePath);
    if(!file.exists())
    {
        result.status = eReadStatus::MISSING;
        return result;
    }

    if(!file.open(QIODevice::ReadOnly))
    {
        result.status = eReadStatus::UNREADABLE;
        result.error = file.errorString();
        qCWarning(FS) << "Couldn't open" << filePath << ":" << result.error;
        return result;
    }

    const QByteArray raw = file.readAll();
    if(file.error() != QFileDevice::NoError)
    {
        result.status = eReadStatus::UNREADABLE;
        result.error = file.errorString();
        qCWarning(FS) << "Couldn't read" << filePath << ":" << result.error;
        return result;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
    const bool validObject = parseError.error == QJsonParseError::NoError && doc.isObject();
    const bool validFiles = validObject
                            && (!doc.object().contains(QStringLiteral("files"))
                                || doc.object().value(QStringLiteral("files")).isObject());
    if(!validFiles)
    {
        result.status = eReadStatus::CORRUPT;
        result.error = parseError.error != QJsonParseError::NoError
                           ? parseError.errorString()
                           : QObject::tr("Invalid mod metadata format");
        if(arg_backupIfCorrupt) result.backupPath = mf_backupCorruptFile(filePath, raw);
        qCWarning(FS) << "Malformed mod metadata in" << filePath << ":" << result.error
                      << (result.backupPath.isEmpty() ? QString() : QStringLiteral("backup: ") + result.backupPath);
        return result;
    }

    result.status = eReadStatus::OK;
    result.files = doc.object().value(QStringLiteral("files")).toObject();
    return result;
}

QJsonObject ModSidecar::read(const QString& arg_contentDir)
{
    return readChecked(arg_contentDir, false).files;
}

bool ModSidecar::write(const QString& arg_contentDir, const QJsonObject& arg_files, QString* argp_error)
{
    if(arg_contentDir.isEmpty())
    {
        mf_setError(argp_error, QObject::tr("No content folder available"));
        return false;
    }

    const QString filePath = path(arg_contentDir);
    const ReadResult existing = readChecked(arg_contentDir, true);
    if(!existing.ok())
    {
        const QString message = mf_refusalMessage(existing, filePath);
        qCWarning(FS) << message;
        mf_setError(argp_error, message);
        return false;
    }

    return mf_writePayload(arg_contentDir, arg_files, argp_error);
}

bool ModSidecar::setEntry(const QString& arg_contentDir,
                          const QString& arg_baseFileName,
                          const QJsonObject& arg_entry,
                          QString* argp_error)
{
    if(arg_contentDir.isEmpty()) return false;

    const ReadResult existing = readChecked(arg_contentDir, true);
    if(!existing.ok())
    {
        const QString message = mf_refusalMessage(existing, path(arg_contentDir));
        qCWarning(FS) << message;
        mf_setError(argp_error, message);
        return false;
    }

    QJsonObject files = existing.files;
    files[arg_baseFileName] = arg_entry;
    if(!mf_writePayload(arg_contentDir, files, argp_error))
    {
        qCWarning(FS) << "Couldn't update" << path(arg_contentDir);
        return false;
    }
    return true;
}

bool ModSidecar::removeEntry(const QString& arg_contentDir,
                             const QString& arg_baseFileName,
                             QString* argp_error)
{
    if(arg_contentDir.isEmpty()) return false;

    const ReadResult existing = readChecked(arg_contentDir, true);
    if(!existing.ok())
    {
        const QString message = mf_refusalMessage(existing, path(arg_contentDir));
        qCWarning(FS) << message;
        mf_setError(argp_error, message);
        return false;
    }

    QJsonObject files = existing.files;
    if(!files.contains(arg_baseFileName)) return true;

    files.remove(arg_baseFileName);
    if(!mf_writePayload(arg_contentDir, files, argp_error))
    {
        qCWarning(FS) << "Couldn't update" << path(arg_contentDir);
        return false;
    }
    return true;
}
