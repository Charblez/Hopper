//---------------------------------------------------------------------------
// Filename: AppSettings.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "AppSettings.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString AppSettings::activeTheme() const { return m_activeTheme; }
QString AppSettings::serversDir() const { return m_serversDir.absolutePath(); }
QString AppSettings::clientsDir() const { return m_clientsDir.absolutePath(); }
QString AppSettings::defaultClientsDir() { return QCoreApplication::applicationDirPath() + "/clients"; }
bool AppSettings::hideWhilePlaying() const { return m_hideWhilePlaying; }
bool AppSettings::showClients() const { return m_showClients; }
bool AppSettings::minimizeToTray() const { return m_minimizeToTray; }
bool AppSettings::detachServersOnClose() const { return m_detachServersOnClose; }
bool AppSettings::launchOnSystemBoot() const { return m_launchOnSystemBoot; }
int AppSettings::consoleLinesBufferLimit() const { return m_consoleLinesBufferLimit; }
QString AppSettings::curseForgeApiKey() const { return m_curseForgeApiKey; }

void AppSettings::setActiveTheme(const QString& arg_theme)
{
    if(arg_theme != m_activeTheme)
    {
        m_activeTheme = arg_theme;
        emit activeThemeChanged();
    }
}

void AppSettings::setServersDir(const QString& arg_dir)
{
    if(arg_dir != m_serversDir.absolutePath())
    {
        m_serversDir = arg_dir;
        emit serversDirChanged();
    }
}

void AppSettings::setClientsDir(const QString& arg_dir)
{
    if(arg_dir != m_clientsDir.absolutePath())
    {
        m_clientsDir = arg_dir;
        emit clientsDirChanged();
    }
}

void AppSettings::setHideWhilePlaying(const bool arg_hide)
{
    if(arg_hide != m_hideWhilePlaying)
    {
        m_hideWhilePlaying = arg_hide;
        emit hideWhilePlayingChanged();
    }
}

void AppSettings::setShowClients(const bool arg_show)
{
    if(arg_show != m_showClients)
    {
        m_showClients = arg_show;
        emit showClientsChanged();
    }
}

void AppSettings::setMinimizeToTray(const bool arg_minimize)
{
    if(arg_minimize != m_minimizeToTray)
    {
        m_minimizeToTray = arg_minimize;
        emit minimizeToTrayChanged();
    }
}

void AppSettings::setDetachServersOnClose(const bool arg_detach)
{
    if(arg_detach != m_detachServersOnClose)
    {
        m_detachServersOnClose = arg_detach;
        emit detachServersOnCloseChanged();
    }
}

void AppSettings::setLaunchOnSystemBoot(const bool arg_boot)
{
    if(arg_boot != m_launchOnSystemBoot)
    {
        m_launchOnSystemBoot = arg_boot;
        emit launchOnSystemBootChanged();
    }
}

void AppSettings::setConsoleLinesBufferLimit(const int arg_limit)
{
    if(arg_limit < 10 || arg_limit > 100000) return;
    if(arg_limit != m_consoleLinesBufferLimit)
    {
        m_consoleLinesBufferLimit = arg_limit;
        emit consoleLinesBufferLimitChanged();
    }
}

void AppSettings::setCurseForgeApiKey(const QString& arg_key)
{
    const QString key = arg_key.trimmed();
    if(key != m_curseForgeApiKey)
    {
        m_curseForgeApiKey = key;
        emit curseForgeApiKeyChanged();
    }
}
