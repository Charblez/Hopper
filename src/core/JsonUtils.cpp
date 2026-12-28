//---------------------------------------------------------------------------
// Filename: JsonUtils.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonUtils.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QSaveFile>

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    bool sf_write(const QString& arg_path, const QJsonDocument& arg_document, QString* argp_error)
    {
        QSaveFile file(arg_path);
        if(file.open(QIODevice::WriteOnly))
        {
            //Short writes are remembered and make commit() fail
            file.write(arg_document.toJson());
            if(file.commit()) return true;
        }

        if(argp_error) *argp_error = file.errorString();
        return false;
    }
}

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
    return sf_write(arg_path, QJsonDocument(arg_object), argp_error);
}

bool JsonUtils::writeArray(const QString& arg_path, const QJsonArray& arg_array, QString* argp_error)
{
    return sf_write(arg_path, QJsonDocument(arg_array), argp_error);
}
