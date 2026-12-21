//---------------------------------------------------------------------------
// Filename: LogLines.h
// Author: Charles Bassani
// Description: Splits and filters log text for the log and console views
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>
#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace LogLines
{
    //Lines without their endings; a trailing newline adds no empty line
    QStringList split(const QString& arg_text);

    //Lines whose level is in the mask and that contain the search text.
    //arg_levels holds one level per line.
    QStringList filter(const QStringList& arg_lines, const QList<int>& arg_levels,
                       int arg_levelMask, const QString& arg_search);
}
