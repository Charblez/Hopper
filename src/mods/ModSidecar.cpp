//---------------------------------------------------------------------------
// Filename: ModSidecar.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModSidecar.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

#include "../core/Logging.h"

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

QJsonObject ModSidecar::read(const QString& arg_contentDir)
{
    QFile file(path(arg_contentDir));
    if(!file.exists()) return {};
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        qCWarning(FS) << "Couldn't open" << file.fileName() << ":" << file.errorString();
        return {};
    }

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if(!doc.isObject())
    {
        qCWarning(FS) << "Ignoring malformed mod metadata in" << file.fileName();
        return {};
    }

    return doc.object().value("files").toObject();
}

bool ModSidecar::write(const QString& arg_contentDir, const QJsonObject& arg_files)
{
    if(!QDir().mkpath(arg_contentDir)) return false;

    QJsonObject root;
    root["files"] = arg_files;

    QSaveFile file(path(arg_contentDir));
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return file.commit();
}

void ModSidecar::setEntry(const QString& arg_contentDir, const QString& arg_baseFileName, const QJsonObject& arg_entry)
{
    if(arg_contentDir.isEmpty()) return;

    QJsonObject files = read(arg_contentDir);
    files[arg_baseFileName] = arg_entry;
    if(!write(arg_contentDir, files)) qCWarning(FS) << "Couldn't update" << path(arg_contentDir);
}

void ModSidecar::removeEntry(const QString& arg_contentDir, const QString& arg_baseFileName)
{
    if(arg_contentDir.isEmpty()) return;

    QJsonObject files = read(arg_contentDir);
    if(!files.contains(arg_baseFileName)) return;

    files.remove(arg_baseFileName);
    if(!write(arg_contentDir, files)) qCWarning(FS) << "Couldn't update" << path(arg_contentDir);
}
