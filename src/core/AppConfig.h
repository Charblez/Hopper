//---------------------------------------------------------------------------
// Filename: AppConfig.h
// Author: Charles Bassani
// Description: Data container for application config values
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QStringList>
#include <QDir>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct AppConfig
{
    QString activeTheme;
    int defaultJavaXms;
    int defaultJavaXmx;
    QString defaultJavaBinary;
    QStringList defaultJavaArgs;
    QDir serversDir;
    int homePageCardSize;
    int homePageSortDir;
    int homePageSortMode;
};
