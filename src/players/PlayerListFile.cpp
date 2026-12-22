//---------------------------------------------------------------------------
// Filename: PlayerListFile.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerListFile.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimeZone>

#include "src/core/JsonUtils.h"
#include "src/players/PlayerIdentity.h"
#include "src/properties/ServerPropertiesFile.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define MAX_FILE_BYTES (16 * 1024 * 1024)

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    QString sf_tr(const char* arg_text)
    {
        return QCoreApplication::translate("PlayerListFile", arg_text);
    }

    //"2026-12-21 18:00:00 -0500"; "forever" has no date
    QDateTime sf_date(const QString& arg_text)
    {
        const QDateTime local = QDateTime::fromString(arg_text.left(19), "yyyy-MM-dd HH:mm:ss");
        const QString offset = arg_text.mid(20);
        if(!local.isValid() || offset.size() != 5) return local;

        const int minutes = offset.mid(1, 2).toInt() * 60 + offset.mid(3, 2).toInt();
        const int seconds = (offset.startsWith('-') ? -60 : 60) * minutes;
        return QDateTime(local.date(), local.time(), QTimeZone::fromSecondsAheadOfUtc(seconds));
    }

    bool sf_readArray(const QString& arg_path, QJsonArray& arg_array, QString* argp_error)
    {
        arg_array = {};
        QFile file(arg_path);
        if(!file.exists()) return true;

        QString error;
        if(!file.open(QIODevice::ReadOnly)) error = file.errorString();
        else if(file.size() > MAX_FILE_BYTES) error = sf_tr("The file is too large.");
        else
        {
            const QByteArray contents = file.readAll();
            const QJsonDocument document = QJsonDocument::fromJson(contents);
            if(document.isArray()) arg_array = document.array();
            else error = sf_tr("The file isn't a valid player list.");
        }

        if(argp_error) *argp_error = error;
        return error.isEmpty();
    }

    //By id; by name only when one of them has no id
    bool sf_isPlayer(const QJsonObject& arg_entry, const QString& arg_uuid, const QString& arg_name)
    {
        const QString uuid = PlayerIdentity::normalizedUuid(arg_entry.value("uuid").toString());
        const QString wanted = PlayerIdentity::normalizedUuid(arg_uuid);
        if(!uuid.isEmpty() && !wanted.isEmpty()) return uuid == wanted;
        return arg_entry.value("name").toString().compare(arg_name, Qt::CaseInsensitive) == 0;
    }

    QJsonArray sf_without(const QJsonArray& arg_array, const QString& arg_uuid, const QString& arg_name)
    {
        QJsonArray kept;
        for(const QJsonValue& value : arg_array)
            if(!sf_isPlayer(value.toObject(), arg_uuid, arg_name)) kept.append(value);
        return kept;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString PlayerListFile::fileName(eKind arg_kind)
{
    switch(arg_kind)
    {
        case NAME_CACHE: return QStringLiteral("usercache.json");
        case OPS: return QStringLiteral("ops.json");
        case WHITELIST: return QStringLiteral("whitelist.json");
        case BANS: return QStringLiteral("banned-players.json");
    }
    Q_UNREACHABLE_RETURN(QString());
}

bool PlayerListFile::read(const QDir& arg_serverDir, eKind arg_kind, QList<Entry>& arg_entries, QString* argp_error)
{
    QJsonArray array;
    if(!sf_readArray(arg_serverDir.filePath(fileName(arg_kind)), array, argp_error)) return false;

    arg_entries.clear();
    for(const QJsonValue& value : std::as_const(array))
    {
        const QJsonObject object = value.toObject();
        Entry entry;
        entry.uuid = PlayerIdentity::normalizedUuid(object.value("uuid").toString());
        entry.name = object.value("name").toString().trimmed();
        entry.reason = object.value("reason").toString();
        if(arg_kind == BANS) entry.expires = sf_date(object.value("expires").toString());
        if(!entry.name.isEmpty() || !entry.uuid.isEmpty()) arg_entries.append(entry);
    }
    return true;
}

QHash<QString, QDateTime> PlayerListFile::lastPlayed(const QDir& arg_serverDir)
{
    QHash<QString, QDateTime> dates;
    const QDir world(arg_serverDir.filePath(ServerPropertiesFile::value(arg_serverDir.filePath("server.properties"),
                                                                        "level-name", "world")));
    //Minecraft 26.1 moved playerdata to players/data
    for(const char* folder : {"playerdata", "players/data"})
    {
        const QFileInfoList files = QDir(world.filePath(folder)).entryInfoList({"*.dat"}, QDir::Files);
        for(const QFileInfo& file : files)
        {
            const QString uuid = PlayerIdentity::normalizedUuid(file.completeBaseName());
            if(!uuid.isEmpty()) dates.insert(uuid, qMax(dates.value(uuid), file.lastModified()));
        }
    }
    return dates;
}

bool PlayerListFile::add(const QDir& arg_serverDir, eKind arg_kind, const QString& arg_uuid, const QString& arg_name,
                         const QJsonObject& arg_details, QString* argp_error)
{
    const QString path = arg_serverDir.filePath(fileName(arg_kind));
    QJsonArray array;
    if(!sf_readArray(path, array, argp_error)) return false;

    //An expired ban may still be listed, so replace rather than skip
    array = sf_without(array, arg_uuid, arg_name);

    QJsonObject entry = arg_details;
    entry.insert("uuid", PlayerIdentity::dashedUuid(arg_uuid));
    entry.insert("name", arg_name);
    array.append(entry);
    return JsonUtils::writeArray(path, array, argp_error);
}

bool PlayerListFile::remove(const QDir& arg_serverDir, eKind arg_kind, const QString& arg_uuid, const QString& arg_name,
                            QString* argp_error)
{
    const QString path = arg_serverDir.filePath(fileName(arg_kind));
    QJsonArray array;
    if(!sf_readArray(path, array, argp_error)) return false;

    const QJsonArray kept = sf_without(array, arg_uuid, arg_name);
    return kept.size() == array.size() || JsonUtils::writeArray(path, kept, argp_error);
}

QJsonObject PlayerListFile::opDetails(int arg_level)
{
    return {{"level", arg_level}, {"bypassesPlayerLimit", false}};
}

QJsonObject PlayerListFile::banDetails(const QString& arg_reason)
{
    return {{"created", QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd HH:mm:ss") + " +0000"},
            {"source", "Server"},
            {"expires", "forever"},
            {"reason", arg_reason.isEmpty() ? QStringLiteral("Banned by an operator.") : arg_reason}};
}
