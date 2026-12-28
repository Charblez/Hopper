//---------------------------------------------------------------------------
// Filename: Theme.h
// Author: Charles Bassani
// Description: Colors to be loaded into ThemeManager
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QColor>
#include <QString>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct Theme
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
    QColor surface3;
    QColor good;
    QColor goodFill;
    QColor warning;
    QColor warningFill;
    QColor bad;
    QColor badFill;
    QColor danger;
    QColor dangerFill;
    QString font;
    int outerRadiusPx = 0;
    int innerRadiusPx = 0;
    int borderWidthPx = 0;
    int fieldHeightPx = 0;
    int transitionTime = 0;
    int contentSpacingPx = 0;
};
