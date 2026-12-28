//---------------------------------------------------------------------------
// Filename: ThemeManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ThemeManager.h"
//---------------------------------------------------------------------------

#include <QFontDatabase>

#include "src/core/Logging.h"
#include "src/core/SettingsManager.h"
#include "src/theme/JsonThemeHandler.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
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

bool ThemeManager::loadTheme(const QString &arg_themeName)
{
    if(m_activeTheme.name == arg_themeName) return true;

    QString errorMsg;
    if(!JsonThemeHandler::loadTheme(m_activeTheme, arg_themeName, &errorMsg))
    {
        emit themeLoadFailed(errorMsg);
        qCWarning(THEME) << "Failed to load theme: " << arg_themeName;
        return false;
    }
    else
    {
        emit themeLoaded();
        qCDebug(THEME) << "Loaded theme: " << arg_themeName;
        return true;
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ThemeManager::init()
{
    QObject::connect(&SettingsManager::instance(), &SettingsManager::appSettingsSaved,
                     this, [this]() { loadTheme(SettingsManager::instance().appSettings()->activeTheme()); });
    QString errorMsg;
    QString theme = SettingsManager::instance().appSettings()->activeTheme();
    if(!JsonThemeHandler::loadTheme(m_activeTheme, theme, &errorMsg))
    {
        qCWarning(THEME) << "Failed to load theme: " << theme
                         << "Attempting to load default theme. Error:" << errorMsg;

        if(!JsonThemeHandler::loadTheme(m_activeTheme, "default", &errorMsg))
        {
            qCWarning(THEME) << "Failed to load default theme. "
                                "Attempting to regenerate default theme. Error:" << errorMsg;

            Theme defaultTheme = {
                .name          = "default",
                .contrast      = QColor::fromRgba(0xFFf4f7f8),
                .contrastDull  = QColor::fromRgba(0xFF8b9692),
                .highlight     = QColor::fromRgba(0xFFff7a3d),
                .primary0      = QColor::fromRgba(0xFFff7a3d),
                .primary1      = QColor::fromRgba(0xFFff9a5f),
                .primary2      = QColor::fromRgba(0xFFffc08a),
                .primaryFill   = QColor::fromRgba(0x26ff7a3d),
                .surface0      = QColor::fromRgba(0xFF111315),
                .surface1      = QColor::fromRgba(0xFF181c20),
                .surface2      = QColor::fromRgba(0xFF22282d),
                .surface3      = QColor::fromRgba(0xFF2e363d),
                .good          = QColor::fromRgba(0xFF58c78a),
                .goodFill      = QColor::fromRgba(0x2938a663),
                .warning       = QColor::fromRgba(0xFFe0b84d),
                .warningFill   = QColor::fromRgba(0x26d99e2e),
                .bad           = QColor::fromRgba(0xFFee6666),
                .badFill       = QColor::fromRgba(0x24e63838),
                .danger        = QColor::fromRgba(0xFFee6666),
                .dangerFill    = QColor::fromRgba(0x24e63838),
                .font          = QString("Inter"),
                .outerRadiusPx = 24,
                .innerRadiusPx = 16,
                .borderWidthPx = 2,
                .fieldHeightPx = 36,
                .transitionTime = 150,
                .contentSpacingPx = 8
            };

            if(!JsonThemeHandler::saveTheme(defaultTheme, &errorMsg))
            {
                qCCritical(CORE) << "Couldn't regenerate default theme. "
                                 "Error:" << errorMsg;
                return false;
            }

            m_activeTheme = defaultTheme;
        }
    }

    SettingsManager::instance().appSettings()->setActiveTheme(m_activeTheme.name);
    emit themeLoaded();

    m_themesList = JsonThemeHandler::getThemes();
    emit themesListChanged();
    return true;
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
QColor ThemeManager::surface3() const { return m_activeTheme.surface3; }
QColor ThemeManager::good() const { return m_activeTheme.good; }
QColor ThemeManager::goodFill() const { return m_activeTheme.goodFill; }
QColor ThemeManager::warning() const { return m_activeTheme.warning; }
QColor ThemeManager::warningFill() const { return m_activeTheme.warningFill; }
QColor ThemeManager::bad() const { return m_activeTheme.bad; }
QColor ThemeManager::badFill() const { return m_activeTheme.badFill; }
QColor ThemeManager::danger() const { return m_activeTheme.danger; }
QColor ThemeManager::dangerFill() const { return m_activeTheme.dangerFill; }
QString ThemeManager::font() const { return m_activeTheme.font; }
QString ThemeManager::monoFont() const { return QFontDatabase::systemFont(QFontDatabase::FixedFont).family(); }
//The app's only text sizes and weights. They live here rather than in theme
//files because a theme file missing a key is rejected.
QFont ThemeManager::titleFont() const { return mf_textStyle(24, QFont::DemiBold); }
QFont ThemeManager::headingFont() const { return mf_textStyle(18, QFont::DemiBold); }
QFont ThemeManager::subheadingFont() const { return mf_textStyle(15, QFont::DemiBold); }
QFont ThemeManager::bodyFont() const { return mf_textStyle(13, QFont::Medium); }
QFont ThemeManager::captionFont() const { return mf_textStyle(12, QFont::Normal); }
QFont ThemeManager::consoleFont() const
{
    QFont font(monoFont());
    font.setPixelSize(12);
    return font;
}
int ThemeManager::outerRadiusPx() const { return m_activeTheme.outerRadiusPx; }
int ThemeManager::innerRadiusPx() const { return m_activeTheme.innerRadiusPx; }
int ThemeManager::borderWidthPx() const { return m_activeTheme.borderWidthPx; }
int ThemeManager::fieldHeightPx() const { return m_activeTheme.fieldHeightPx; }
int ThemeManager::transitionTime() const { return m_activeTheme.transitionTime; }
int ThemeManager::contentSpacingPx() const { return m_activeTheme.contentSpacingPx; }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
ThemeManager::ThemeManager(QObject* argp_parent)
    : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QFont ThemeManager::mf_textStyle(int arg_pixelSize, QFont::Weight arg_weight) const
{
    QFont font(m_activeTheme.font);
    font.setPixelSize(arg_pixelSize);
    font.setWeight(arg_weight);
    return font;
}
