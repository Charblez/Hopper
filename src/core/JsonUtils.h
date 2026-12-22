//---------------------------------------------------------------------------
// Filename: JsonUtils.h
// Author: Charles Bassani
// Description: Utility class for json handling
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QStringList>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JsonUtils
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static QStringList stringListFromValue(const QJsonValue& arg_value);

    //Both replace the file atomically, so a failed write keeps the old contents
    static bool writeObject(const QString& arg_path, const QJsonObject& arg_object, QString* argp_error = nullptr);
    static bool writeArray(const QString& arg_path, const QJsonArray& arg_array, QString* argp_error = nullptr);
};
