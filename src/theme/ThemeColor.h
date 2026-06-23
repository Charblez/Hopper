//---------------------------------------------------------------------------
// Filename: ThemeColor.h
// Author: Charles Bassani
// Description: Colors to be loaded into ThemeManager
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QColor>
#include <QFont>
#include <QString>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ThemeColor
{
    QString name;
    QColor contrast;
    QColor contrastDull;
    QColor highlight;
    QColor primary0;
    QColor primary1;
    QColor primary2;
    QColor primaryFill;
    QColor surface0;
    QColor surface1;
    QColor surface2;
    QColor good;
    QColor goodFill;
    QColor warning;
    QColor warningFill;
    QColor bad;
    QColor badFill;
    QColor danger;
    QColor dangerFill;
    QFont font;
};
