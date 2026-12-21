//---------------------------------------------------------------------------
// Filename: LogLines.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LogLines.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QStringList LogLines::split(const QString& arg_text)
{
    QStringList lines = arg_text.split('\n');
    if(!lines.isEmpty() && lines.last().isEmpty()) lines.removeLast();
    for(QString& line : lines)
    {
        if(line.endsWith('\r')) line.chop(1);
    }
    return lines;
}

QStringList LogLines::filter(const QStringList& arg_lines, const QList<int>& arg_levels,
                             int arg_levelMask, const QString& arg_search)
{
    QStringList shown;
    shown.reserve(arg_lines.size());
    for(qsizetype i = 0; i < arg_lines.size(); ++i)
    {
        if(!(arg_levels[i] & arg_levelMask)) continue;
        if(!arg_search.isEmpty() && !arg_lines[i].contains(arg_search, Qt::CaseInsensitive)) continue;
        shown.append(arg_lines[i]);
    }
    return shown;
}
