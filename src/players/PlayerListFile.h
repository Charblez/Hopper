//---------------------------------------------------------------------------
// Filename: PlayerListFile.h
// Author: Charles Bassani
// Description: Reads and edits Minecraft's ops, whitelist, ban and name
//              cache files, and finds when players last played
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QDir>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerListFile
{
public:
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum eKind
    {
        NAME_CACHE = 0,
        OPS,
        WHITELIST,
        BANS
    };

    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Entry
    {
        QString uuid;       //Normalized
        QString name;
        QString reason;     //Bans only
        QDateTime expires;  //Bans only; invalid means never
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    PlayerListFile() = delete;

    static QString fileName(eKind arg_kind);

    //A missing file is an empty list. Fails on anything that isn't a JSON
    //list, e.g. while the server is still writing it.
    static bool read(const QDir& arg_serverDir, eKind arg_kind, QList<Entry>& arg_entries, QString* argp_error = nullptr);

    //When the world last saved each player, by normalized id. Lists a folder
    //with one file per player, so not for every refresh.
    static QHash<QString, QDateTime> lastPlayed(const QDir& arg_serverDir);

    //Both keep every other entry as it is and refuse to touch a broken file.
    //Only for stopped servers, which read these files when they start.
    static bool add(const QDir& arg_serverDir, eKind arg_kind, const QString& arg_uuid, const QString& arg_name,
                    const QJsonObject& arg_details, QString* argp_error = nullptr);
    static bool remove(const QDir& arg_serverDir, eKind arg_kind, const QString& arg_uuid, const QString& arg_name,
                       QString* argp_error = nullptr);

    //What the server itself would write for a new operator or ban
    static QJsonObject opDetails(int arg_level);
    static QJsonObject banDetails(const QString& arg_reason);
};
