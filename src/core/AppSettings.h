//---------------------------------------------------------------------------
// Filename: AppSettings.h
// Author: Charles Bassani
// Description: Data container for application config values
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QDir>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class AppSettings : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString activeTheme READ activeTheme WRITE setActiveTheme NOTIFY activeThemeChanged)
    Q_PROPERTY(QString serversDir READ serversDir WRITE setServersDir NOTIFY serversDirChanged)
    Q_PROPERTY(bool minimizeToTray READ minimizeToTray WRITE setMinimizeToTray NOTIFY minimizeToTrayChanged)
    Q_PROPERTY(bool detachServersOnClose READ detachServersOnClose WRITE setDetachServersOnClose NOTIFY detachServersOnCloseChanged)
    Q_PROPERTY(bool launchOnSystemBoot READ launchOnSystemBoot WRITE setLaunchOnSystemBoot NOTIFY launchOnSystemBootChanged)
    Q_PROPERTY(int consoleLinesBufferLimit READ consoleLinesBufferLimit WRITE setConsoleLinesBufferLimit NOTIFY consoleLinesBufferLimitChanged)
    Q_PROPERTY(QString curseForgeApiKey READ curseForgeApiKey WRITE setCurseForgeApiKey NOTIFY curseForgeApiKeyChanged)

public:
    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString activeTheme() const { return m_activeTheme; }
    QString serversDir() const { return m_serversDir.absolutePath(); }
    bool minimizeToTray() const { return m_minimizeToTray; }
    bool detachServersOnClose() const { return m_detachServersOnClose; }
    bool launchOnSystemBoot() const { return m_launchOnSystemBoot; }
    int consoleLinesBufferLimit() const { return m_consoleLinesBufferLimit; }
    QString curseForgeApiKey() const { return m_curseForgeApiKey; }

    void setActiveTheme(const QString& arg_theme)
    {
        if(arg_theme != m_activeTheme)
        {
            m_activeTheme = arg_theme;
            emit activeThemeChanged();
        }
    }

    void setServersDir(const QString& arg_dir)
    {
        if(arg_dir != m_serversDir.absolutePath())
        {
            m_serversDir = arg_dir;
            emit serversDirChanged();
        }
    }

    void setMinimizeToTray(const bool arg_minimize)
    {
        if(arg_minimize != m_minimizeToTray)
        {
            m_minimizeToTray = arg_minimize;
            emit minimizeToTrayChanged();
        }
    }

    void setDetachServersOnClose(const bool arg_detach)
    {
        if(arg_detach != m_detachServersOnClose)
        {
            m_detachServersOnClose = arg_detach;
            emit detachServersOnCloseChanged();
        }
    }

    void setLaunchOnSystemBoot(const bool arg_boot)
    {
        if(arg_boot != m_launchOnSystemBoot)
        {
            m_launchOnSystemBoot = arg_boot;
            emit launchOnSystemBootChanged();
        }
    }

    void setConsoleLinesBufferLimit(const int arg_limit)
    {
        if(arg_limit < 10 || arg_limit > 100000) return;
        if(arg_limit != m_consoleLinesBufferLimit)
        {
            m_consoleLinesBufferLimit = arg_limit;
            emit consoleLinesBufferLimitChanged();
        }
    }

    //Personal key from console.curseforge.com; never logged
    void setCurseForgeApiKey(const QString& arg_key)
    {
        const QString key = arg_key.trimmed();
        if(key != m_curseForgeApiKey)
        {
            m_curseForgeApiKey = key;
            emit curseForgeApiKeyChanged();
        }
    }

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_activeTheme;
    QDir m_serversDir;
    bool m_minimizeToTray = false;
    bool m_detachServersOnClose = false;
    bool m_launchOnSystemBoot = false;
    int m_consoleLinesBufferLimit = 1000;
    QString m_curseForgeApiKey;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void activeThemeChanged();
    void serversDirChanged();
    void minimizeToTrayChanged();
    void detachServersOnCloseChanged();
    void launchOnSystemBootChanged();
    void consoleLinesBufferLimitChanged();
    void curseForgeApiKeyChanged();
};
