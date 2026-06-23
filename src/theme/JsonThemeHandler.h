//---------------------------------------------------------------------------
// Filename: JsonThemeHandler.h
// Author: Charles Bassani
// Description: Handles saving and retrieving themes to and from the
//              filesystem via json objects
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QObject>
#include <QString>

#include "ThemeColor.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JsonThemeHandler : public QObject
{
public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    JsonThemeHandler(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static QStringList getThemes();
    static void saveTheme(ThemeColor& arg_theme);
    static bool loadTheme(ThemeColor& arg_theme, const QString& arg_themeName);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static QDir mf_checkThemeFolderExistance();
};
