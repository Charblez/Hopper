//---------------------------------------------------------------------------
// Filename: AssetIndex.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "AssetIndex.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QRegularExpression>

#include "GamePaths.h"
#include "../mods/ZipArchive.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString sf_copiesPath(const QString& arg_id) { return GamePaths::assets().filePath("virtual/" + arg_id); }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool AssetIndex::load(const QString& arg_id, QString* argp_error)
{
    QFile file(GamePaths::assets().filePath("indexes/" + arg_id + ".json"));
    const QJsonObject json = file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object()
                                                            : QJsonObject();
    const QJsonObject objects = json.value("objects").toObject();
    if(objects.isEmpty())
    {
        *argp_error = QObject::tr("The asset list %1 can't be read. Try again.").arg(arg_id);
        return false;
    }

    const bool copies = json.value("virtual").toBool() || json.value("map_to_resources").toBool();
    m_copiesPath = copies ? sf_copiesPath(arg_id) : QString();
    m_objects.clear();

    //Hashes and names become paths, so neither may point elsewhere
    static const QRegularExpression hashRegex(QRegularExpression::anchoredPattern("[0-9a-f]{40}"));
    for(auto it = objects.constBegin(); it != objects.constEnd(); ++it)
    {
        const QJsonObject object = it.value().toObject();
        const QString hash = object.value("hash").toString();
        if(!hashRegex.match(hash).hasMatch() || !ZipArchive::isSafeRelativePath(it.key()))
        {
            *argp_error = QObject::tr("The asset list %1 has an invalid entry: %2").arg(arg_id, it.key());
            return false;
        }
        m_objects.insert(it.key(), {hash.toLatin1(), object.value("size").toInteger(-1)});
    }
    return true;
}

QList<GameFile> AssetIndex::files(const QString& arg_baseUrl) const
{
    QList<GameFile> files;
    files.reserve(m_objects.size());
    for(const Object& object : m_objects)
    {
        files.append({arg_baseUrl + QString::fromLatin1(object.hash.first(2) + '/' + object.hash),
                      mf_objectPath(object.hash), object.hash, object.size});
    }
    return files;
}

bool AssetIndex::needsCopies() const { return !m_copiesPath.isEmpty(); }

bool AssetIndex::writeCopies(QString* argp_error) const
{
    for(auto it = m_objects.constBegin(); it != m_objects.constEnd(); ++it)
    {
        const QString source = mf_objectPath(it->hash);
        const QFileInfo target(ZipArchive::safeJoin(m_copiesPath, it.key()));
        if(target.isFile() && target.size() == QFileInfo(source).size()) continue;

        QFile::remove(target.filePath());
        if(!QDir().mkpath(target.path()) || !QFile::copy(source, target.filePath()))
        {
            *argp_error = QObject::tr("Couldn't write %1. Check the free disk space and try again.")
                              .arg(QDir::toNativeSeparators(target.filePath()));
            return false;
        }
    }
    return true;
}

QString AssetIndex::gameAssetsPath(const QString& arg_id)
{
    const QString copies = sf_copiesPath(arg_id);
    return !arg_id.isEmpty() && QFileInfo(copies).isDir() ? copies : GamePaths::assets().path();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString AssetIndex::mf_objectPath(const QByteArray& arg_hash)
{
    return GamePaths::assets().filePath("objects/" + QString::fromLatin1(arg_hash.first(2) + '/' + arg_hash));
}
