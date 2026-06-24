//---------------------------------------------------------------------------
// Filename: ThemeManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ThemeManager.h"
//---------------------------------------------------------------------------

#include "JsonThemeHandler.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
Theme ThemeManager::m_activeTheme;
QStringList ThemeManager::m_themesList;

ThemeManager &ThemeManager::instance()
{
    static ThemeManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ThemeManager::refreshThemes()
{
    m_themesList = JsonThemeHandler::getThemes();
    emit themesListChanged();
}

bool ThemeManager::loadTheme(const QString &arg_theme)
{
    bool ret = JsonThemeHandler::loadTheme(m_activeTheme, arg_theme);
    if(ret) emit instance().themeChanged();
    return ret;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QStringList ThemeManager::themes() const { return m_themesList; }
QString ThemeManager::themeName() const { return m_activeTheme.name; }
QColor ThemeManager::contrast() const { return m_activeTheme.contrast; }
QColor ThemeManager::contrastDull() const { return m_activeTheme.contrastDull; }
QColor ThemeManager::highlight() const { return m_activeTheme.highlight; }
QColor ThemeManager::primary0() const { return m_activeTheme.primary0; }
QColor ThemeManager::primary1() const { return m_activeTheme.primary1; }
QColor ThemeManager::primary2() const { return m_activeTheme.primary2; }
QColor ThemeManager::primaryFill() const { return m_activeTheme.primaryFill; }
QColor ThemeManager::surface0() const { return m_activeTheme.surface0; }
QColor ThemeManager::surface1() const { return m_activeTheme.surface1; }
QColor ThemeManager::surface2() const { return m_activeTheme.surface2; }
QColor ThemeManager::good() const { return m_activeTheme.good; }
QColor ThemeManager::goodFill() const { return m_activeTheme.goodFill; }
QColor ThemeManager::warning() const { return m_activeTheme.warning; }
QColor ThemeManager::warningFill() const { return m_activeTheme.warningFill; }
QColor ThemeManager::bad() const { return m_activeTheme.bad; }
QColor ThemeManager::badFill() const { return m_activeTheme.badFill; }
QColor ThemeManager::danger() const { return m_activeTheme.danger; }
QColor ThemeManager::dangerFill() const { return m_activeTheme.dangerFill; }
QFont ThemeManager::font() const { return m_activeTheme.font; }
int ThemeManager::outerRadiusPx() const { return m_activeTheme.outerRadiusPx; }
int ThemeManager::innerRadiusPx() const { return m_activeTheme.innerRadiusPx; }
int ThemeManager::borderWidthPx() const { return m_activeTheme.borderWidthPx; }
int ThemeManager::fieldHeightPx() const { return m_activeTheme.fieldHeightPx; }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
ThemeManager::ThemeManager(QObject* argp_parent)
    : QObject(argp_parent)
{
    //Load themes
    m_themesList = JsonThemeHandler::getThemes();

    //Load default
    JsonThemeHandler::loadTheme(m_activeTheme, "default");
}

