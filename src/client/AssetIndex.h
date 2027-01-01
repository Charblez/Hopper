//---------------------------------------------------------------------------
// Filename: AssetIndex.h
// Author: Charles Bassani
// Description: The sounds, languages and other files of one game version,
//              stored by hash and shared between versions
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QList>
#include <QString>

#include "GameFileDownloader.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class AssetIndex
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Reads assets/indexes/<id>.json; false with a reason when unusable
    bool load(const QString& arg_id, QString* argp_error);

    //Objects as downloads from arg_baseUrl
    QList<GameFile> files(const QString& arg_baseUrl) const;

    //Versions up to 1.7.2 read assets by name from a folder of copies.
    //Blocking; run off the UI thread.
    bool needsCopies() const;
    bool writeCopies(QString* argp_error) const;

    //Folder old versions read: the copies, or the assets folder without them
    static QString gameAssetsPath(const QString& arg_id);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static QString mf_objectPath(const QByteArray& arg_hash);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    struct Object
    {
        QByteArray hash;
        qint64 size = -1;
    };

    QHash<QString, Object> m_objects;   //By the name the game uses
    QString m_copiesPath;               //Empty when it reads them by hash
};
