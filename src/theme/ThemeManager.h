//---------------------------------------------------------------------------
// Filename: ThemeManager.h
// Author: Charles Bassani
// Description: Handles theming within qml. Centralized source for colors,
//              fonts, etc.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QFont>
#include <QObject>

#include "src/theme/Theme.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ThemeManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QStringList themes READ themes NOTIFY themesListChanged)
    Q_PROPERTY(QString themeName READ themeName NOTIFY themeLoaded)
    Q_PROPERTY(QColor contrast READ contrast NOTIFY themeLoaded)
    Q_PROPERTY(QColor contrastDull READ contrastDull NOTIFY themeLoaded)
    Q_PROPERTY(QColor highlight READ highlight NOTIFY themeLoaded)
    Q_PROPERTY(QColor primary0 READ primary0 NOTIFY themeLoaded)
    Q_PROPERTY(QColor primary1 READ primary1 NOTIFY themeLoaded)
    Q_PROPERTY(QColor primary2 READ primary2 NOTIFY themeLoaded)
    Q_PROPERTY(QColor primaryFill READ primaryFill NOTIFY themeLoaded)
    Q_PROPERTY(QColor surface0 READ surface0 NOTIFY themeLoaded)
    Q_PROPERTY(QColor surface1 READ surface1 NOTIFY themeLoaded)
    Q_PROPERTY(QColor surface2 READ surface2 NOTIFY themeLoaded)
    Q_PROPERTY(QColor surface3 READ surface3 NOTIFY themeLoaded)
    Q_PROPERTY(QColor good READ good NOTIFY themeLoaded)
    Q_PROPERTY(QColor goodFill READ goodFill NOTIFY themeLoaded)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeLoaded)
    Q_PROPERTY(QColor warningFill READ warningFill NOTIFY themeLoaded)
    Q_PROPERTY(QColor bad READ bad NOTIFY themeLoaded)
    Q_PROPERTY(QColor badFill READ badFill NOTIFY themeLoaded)
    Q_PROPERTY(QColor danger READ danger NOTIFY themeLoaded)
    Q_PROPERTY(QColor dangerFill READ dangerFill NOTIFY themeLoaded)
    Q_PROPERTY(QString font READ font NOTIFY themeLoaded)
    Q_PROPERTY(QString monoFont READ monoFont CONSTANT)
    Q_PROPERTY(QFont titleFont READ titleFont NOTIFY themeLoaded)
    Q_PROPERTY(QFont headingFont READ headingFont NOTIFY themeLoaded)
    Q_PROPERTY(QFont subheadingFont READ subheadingFont NOTIFY themeLoaded)
    Q_PROPERTY(QFont bodyFont READ bodyFont NOTIFY themeLoaded)
    Q_PROPERTY(QFont captionFont READ captionFont NOTIFY themeLoaded)
    Q_PROPERTY(QFont consoleFont READ consoleFont CONSTANT)
    Q_PROPERTY(int outerRadiusPx READ outerRadiusPx NOTIFY themeLoaded)
    Q_PROPERTY(int innerRadiusPx READ innerRadiusPx NOTIFY themeLoaded)
    Q_PROPERTY(int borderWidthPx READ borderWidthPx NOTIFY themeLoaded)
    Q_PROPERTY(int fieldHeightPx READ fieldHeightPx NOTIFY themeLoaded)
    Q_PROPERTY(int transitionTime READ transitionTime NOTIFY themeLoaded)
    Q_PROPERTY(int contentSpacingPx READ contentSpacingPx NOTIFY themeLoaded)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    ThemeManager(const ThemeManager&) = delete;
    ThemeManager(ThemeManager&&) = delete;
    ThemeManager& operator=(const ThemeManager&) = delete;
    ThemeManager& operator=(ThemeManager&&) = delete;
    static ThemeManager& instance();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void refreshThemes();
    Q_INVOKABLE bool loadTheme(const QString& arg_themeName);

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    bool init();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QStringList themes() const;
    QString themeName() const;
    QColor contrast() const;
    QColor contrastDull() const;
    QColor highlight() const;
    QColor primary0() const;
    QColor primary1() const;
    QColor primary2() const;
    QColor primaryFill() const;
    QColor surface0() const;
    QColor surface1() const;
    QColor surface2() const;
    QColor surface3() const;
    QColor good() const;
    QColor goodFill() const;
    QColor warning() const;
    QColor warningFill() const;
    QColor bad() const;
    QColor badFill() const;
    QColor danger() const;
    QColor dangerFill() const;
    QString font() const;
    QString monoFont() const;
    QFont titleFont() const;
    QFont headingFont() const;
    QFont subheadingFont() const;
    QFont bodyFont() const;
    QFont captionFont() const;
    QFont consoleFont() const;
    int outerRadiusPx() const;
    int innerRadiusPx() const;
    int borderWidthPx() const;
    int fieldHeightPx() const;
    int transitionTime() const;
    int contentSpacingPx() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ThemeManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QFont mf_textStyle(int arg_pixelSize, QFont::Weight arg_weight) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    Theme m_activeTheme;
    QStringList m_themesList;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void themesListChanged();
    void themeLoaded();
    void themeLoadFailed(const QString& arg_reason);
};
