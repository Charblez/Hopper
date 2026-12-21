//---------------------------------------------------------------------------
// Filename: JsonUtils.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonUtils.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
QStringList JsonUtils::stringListFromValue(const QJsonValue& arg_value)
{
    QStringList ret;
    for(const QJsonValue& value : arg_value.toArray()) ret.append(value.toString());
    return ret;
}

bool JsonUtils::writeObject(const QString& arg_path, const QJsonObject& arg_object, QString* argp_error)
{
    QSaveFile file(arg_path);
    if(file.open(QIODevice::WriteOnly))
    {
        //Short writes are remembered and make commit() fail
        file.write(QJsonDocument(arg_object).toJson());
        if(file.commit()) return true;
    }

    if(argp_error) *argp_error = file.errorString();
    return false;
}
