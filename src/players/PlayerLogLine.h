//---------------------------------------------------------------------------
// Filename: PlayerLogLine.h
// Author: Charles Bassani
// Description: Finds joins, leaves, chat and player ids in console lines
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct PlayerLogLine
{
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum eType
    {
        NONE = 0,
        JOINED,
        LEFT,
        CHAT,
        ONLINE_LIST,
        UUID
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //The whole message has to match, so chat that quotes a join message or an
    //id can't pass for one
    static PlayerLogLine parse(const QString& arg_line);

    //Strips ANSI escape sequences and Minecraft § formatting codes
    static QString stripFormatting(const QString& arg_line);

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    eType type = NONE;
    QString name;
    QString text;           //Chat message, or the id for UUID
    QStringList names;      //ONLINE_LIST only
};
