//---------------------------------------------------------------------------
// Filename: ServerPropertiesFile.h
// Author: Charles Bassani
// Description: Reads and writes server.properties, keeping comments, order
//              and Java properties escaping intact
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>
#include <QMap>
#include <QString>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerPropertiesFile
{
public:
    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Entry
    {
        QString key;
        QString value;
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    ServerPropertiesFile() = delete;

    //Entries in file order with escapes decoded
    static bool read(const QString& arg_path, QList<Entry>& arg_entries, QString* argp_error = nullptr);

    //Single value, or the fallback when the file or key is missing
    static QString value(const QString& arg_path, const QString& arg_key, const QString& arg_fallback = {});

    //Rewrites changed keys in place and appends new ones. Atomic.
    static bool write(const QString& arg_path, const QMap<QString, QString>& arg_changes,
                      QString* argp_error = nullptr);

    static QString unescape(const QString& arg_text);
    static QString escape(const QString& arg_text, bool arg_isKey = false);
};
