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
    Q_PROPERTY(QString clientsDir READ clientsDir WRITE setClientsDir NOTIFY clientsDirChanged)
    Q_PROPERTY(bool hideWhilePlaying READ hideWhilePlaying WRITE setHideWhilePlaying NOTIFY hideWhilePlayingChanged)
    Q_PROPERTY(bool showClients READ showClients WRITE setShowClients NOTIFY showClientsChanged)
    Q_PROPERTY(bool minimizeToTray READ minimizeToTray WRITE setMinimizeToTray NOTIFY minimizeToTrayChanged)
    Q_PROPERTY(bool detachServersOnClose READ detachServersOnClose WRITE setDetachServersOnClose NOTIFY detachServersOnCloseChanged)
    Q_PROPERTY(bool launchOnSystemBoot READ launchOnSystemBoot WRITE setLaunchOnSystemBoot NOTIFY launchOnSystemBootChanged)
    Q_PROPERTY(int consoleLinesBufferLimit READ consoleLinesBufferLimit WRITE setConsoleLinesBufferLimit NOTIFY consoleLinesBufferLimitChanged)
    Q_PROPERTY(QString curseForgeApiKey READ curseForgeApiKey WRITE setCurseForgeApiKey NOTIFY curseForgeApiKeyChanged)

public:
    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString activeTheme() const;
    QString serversDir() const;
    QString clientsDir() const;
    static QString defaultClientsDir();

    //Hides Hopper's window while a client runs
    bool hideWhilePlaying() const;

    //The side bar and home page list clients instead of servers
    bool showClients() const;
    bool minimizeToTray() const;
    bool detachServersOnClose() const;
    bool launchOnSystemBoot() const;
    int consoleLinesBufferLimit() const;
    QString curseForgeApiKey() const;

    void setActiveTheme(const QString& arg_theme);
    void setServersDir(const QString& arg_dir);
    void setClientsDir(const QString& arg_dir);
    void setHideWhilePlaying(const bool arg_hide);
    void setShowClients(const bool arg_show);
    void setMinimizeToTray(const bool arg_minimize);
    void setDetachServersOnClose(const bool arg_detach);
    void setLaunchOnSystemBoot(const bool arg_boot);
    void setConsoleLinesBufferLimit(const int arg_limit);

    //Personal key from console.curseforge.com; never logged
    void setCurseForgeApiKey(const QString& arg_key);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_activeTheme;
    QDir m_serversDir;
    QDir m_clientsDir;
    bool m_hideWhilePlaying = false;
    bool m_showClients = false;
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
    void clientsDirChanged();
    void hideWhilePlayingChanged();
    void showClientsChanged();
    void minimizeToTrayChanged();
    void detachServersOnCloseChanged();
    void launchOnSystemBootChanged();
    void consoleLinesBufferLimitChanged();
    void curseForgeApiKeyChanged();
};
