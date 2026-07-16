//---------------------------------------------------------------------------
// Filename: JsonThemeHandler.h
// Author: Charles Bassani
// Description: Handles saving and retrieving themes to and from the
//              filesystem via json objects
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>

#include "src/theme/Theme.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JsonThemeHandler
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static QStringList getThemes();
    static bool loadTheme(Theme& arg_theme,
                          const QString& arg_themeName,
                          QString* argp_msg = nullptr);
    static bool saveTheme(Theme& arg_theme, QString* argp_msg = nullptr);
    static QString themeFilePath(const QString& arg_themeName);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static void mf_ensureThemesDir();
};
