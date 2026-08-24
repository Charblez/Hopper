//---------------------------------------------------------------------------
// Filename: JsonUtils.h
// Author: Charles Bassani
// Description: Utility class for json handling
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonValue>
#include <QJsonArray>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JsonUtils
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static QStringList stringListFromValue(const QJsonValue& arg_value)
    {
        QStringList ret;
        for(const QJsonValue& arg_val : arg_value.toArray())
        {
            ret.append(arg_val.toString());
        }

        return ret;
    }
};
