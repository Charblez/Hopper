//---------------------------------------------------------------------------
// Filename: ServerPropertySchema.h
// Author: Charles Bassani
// Description: Labels, descriptions and value types for server.properties
//              keys, so they can be edited with fitting controls
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QStringList>
#include <climits>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ServerPropertySchema
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Known keys use their entry; others are inferred from the value
    static ServerPropertySchema describe(const QString& arg_key, const QString& arg_value);

    //Display order of categories
    static QStringList categories();

    //-----------------------------------------------------------------------
    // Public Variables
    //-----------------------------------------------------------------------
    QString key;
    QString label;
    QString description;
    QString category;
    QString type;               //"bool", "int", "enum" or "text"
    QStringList options;        //Choices for "enum"
    int minimum = INT_MIN;      //Bounds for "int"
    int maximum = INT_MAX;
};
