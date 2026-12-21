//---------------------------------------------------------------------------
// Filename: JsonUtils.h
// Author: Charles Bassani
// Description: Utility class for json handling
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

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

    //Replaces the file atomically, so a failed write keeps the old contents
    static bool writeObject(const QString& arg_path, const QJsonObject& arg_object, QString* argp_error = nullptr);
};
