//---------------------------------------------------------------------------
// Filename: ThemeManager.h
// Author: Charles Bassani
// Description: Handles theming within qml. Centralized source for colors,
//              fonts, etc.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include "Theme.h"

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
    Q_PROPERTY(QString themeName READ themeName NOTIFY themeChanged)
    Q_PROPERTY(QColor contrast READ contrast NOTIFY themeChanged)
    Q_PROPERTY(QColor contrastDull READ contrastDull NOTIFY themeChanged)
    Q_PROPERTY(QColor highlight READ highlight NOTIFY themeChanged)
    Q_PROPERTY(QColor primary0 READ primary0 NOTIFY themeChanged)
    Q_PROPERTY(QColor primary1 READ primary1 NOTIFY themeChanged)
    Q_PROPERTY(QColor primary2 READ primary2 NOTIFY themeChanged)
    Q_PROPERTY(QColor primaryFill READ primaryFill NOTIFY themeChanged)
    Q_PROPERTY(QColor surface0 READ surface0 NOTIFY themeChanged)
    Q_PROPERTY(QColor surface1 READ surface1 NOTIFY themeChanged)
    Q_PROPERTY(QColor surface2 READ surface2 NOTIFY themeChanged)
    Q_PROPERTY(QColor good READ good NOTIFY themeChanged)
    Q_PROPERTY(QColor goodFill READ goodFill NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(QColor warningFill READ warningFill NOTIFY themeChanged)
    Q_PROPERTY(QColor bad READ bad NOTIFY themeChanged)
    Q_PROPERTY(QColor badFill READ badFill NOTIFY themeChanged)
    Q_PROPERTY(QColor danger READ danger NOTIFY themeChanged)
    Q_PROPERTY(QColor dangerFill READ dangerFill NOTIFY themeChanged)
    Q_PROPERTY(QFont font READ font NOTIFY themeChanged)
    Q_PROPERTY(int outerRadiusPx READ outerRadiusPx NOTIFY themeChanged)
    Q_PROPERTY(int innerRadiusPx READ outerRadiusPx NOTIFY themeChanged)
    Q_PROPERTY(int borderWidthPx READ outerRadiusPx NOTIFY themeChanged)
    Q_PROPERTY(int fieldHeightPx READ outerRadiusPx NOTIFY themeChanged)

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
    Q_INVOKABLE bool loadTheme(const QString& arg_theme);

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
    QColor good() const;
    QColor goodFill() const;
    QColor warning() const;
    QColor warningFill() const;
    QColor bad() const;
    QColor badFill() const;
    QColor danger() const;
    QColor dangerFill() const;
    QFont font() const;
    int outerRadiusPx() const;
    int innerRadiusPx() const;
    int borderWidthPx() const;
    int fieldHeightPx() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ThemeManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_ensureDefaultTheme();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    static Theme m_activeTheme;
    static QStringList m_themesList;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void themeChanged();
    void themesListChanged();
};