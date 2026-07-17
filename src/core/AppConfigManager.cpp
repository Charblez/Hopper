//---------------------------------------------------------------------------
// Filename: AppConfigManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "AppConfigManager.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>

#include "src/core/Logging.h"
#include "src/core/JsonAppConfigHandler.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
AppConfigManager &AppConfigManager::instance()
{
    static AppConfigManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
bool AppConfigManager::saveChanges()
{
    if(!m_unsavedChanges)
    {
        return true;
    }
    else
    {
        QString errorMsg;
        if(!JsonAppConfigHandler::saveAppConfig(m_scratchPadConfig, &errorMsg))
        {
            emit appConfigSaveFailed(errorMsg);
            qCWarning(CORE) << "Couldn't save changes to app_config.json. Error:" << errorMsg;
            return false;
        }
        else
        {
            m_activeConfig = m_scratchPadConfig;
            m_unsavedChanges = false;

            emit appConfigChanged();
            emit appConfigSaved();
            emit unsavedChangesChanged();

            qCDebug(CORE) << "Saved changes to app_config.json";
            return true;
        }
    }
}

void AppConfigManager::undoChanges()
{
    if(!m_unsavedChanges)
    {
        m_scratchPadConfig = m_activeConfig;
        m_unsavedChanges = false;

        emit appConfigChanged();
        emit unsavedChangesChanged();
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void AppConfigManager::init()
{
    QString errorMsg;
    if(!JsonAppConfigHandler::loadAppConfig(m_activeConfig, &errorMsg))
    {
        qCWarning(CORE) << "Failed to load app_config.json. "
                           "Attempting to regenerate with defaults. Error:" << errorMsg;

        AppConfig defaultConfig = {
            .activeTheme = "default",
            .defaultJavaXms = 1024,
            .defaultJavaXmx = 2048,
            .defaultJavaBinary = "",
            .defaultJavaArgs = {},
            .serversPath = QCoreApplication::applicationDirPath() + "/servers"
        };

        if(!JsonAppConfigHandler::saveAppConfig(defaultConfig, &errorMsg))
        {
            qCFatal(CORE) << "Couldn't regenerate app_config.json with defaults."
                             "Error:" << errorMsg;
            return;
        }

        m_activeConfig = defaultConfig;
    }

    m_scratchPadConfig = m_activeConfig;
    emit appConfigChanged();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString AppConfigManager::activeTheme() const { return m_scratchPadConfig.activeTheme; }
int AppConfigManager::defaultJavaXms() const { return m_scratchPadConfig.defaultJavaXms; }
int AppConfigManager::defaultJavaXmx() const { return m_scratchPadConfig.defaultJavaXmx; }
QString AppConfigManager::defaultJavaBinary() const { return m_scratchPadConfig.defaultJavaBinary; }
QStringList AppConfigManager::defaultJavaArgs() const { return m_scratchPadConfig.defaultJavaArgs; }
QString AppConfigManager::serversPath() const { return m_scratchPadConfig.serversPath; }
bool AppConfigManager::unsavedChanges() const { return m_unsavedChanges; };

void AppConfigManager::setActiveTheme(const QString& arg_theme)
{
    if(arg_theme != m_scratchPadConfig.activeTheme)
    {
        m_scratchPadConfig.activeTheme = arg_theme;
    }

    if(m_scratchPadConfig.activeTheme != m_activeConfig.activeTheme && !m_unsavedChanges)
    {
        m_unsavedChanges = true;
        emit unsavedChangesChanged();
    }
}

void AppConfigManager::setDefaultJavaXms(const int arg_xms)
{
    if(arg_xms != m_scratchPadConfig.defaultJavaXms)
    {
        m_scratchPadConfig.defaultJavaXms = arg_xms;
    }

    if(m_scratchPadConfig.defaultJavaXms != m_activeConfig.defaultJavaXms && !m_unsavedChanges)
    {
        m_unsavedChanges = true;
        emit unsavedChangesChanged();
    }
}

void AppConfigManager::setDefaultJavaXmx(const int arg_xmx)
{
    if(arg_xmx != m_scratchPadConfig.defaultJavaXmx)
    {
        m_scratchPadConfig.defaultJavaXms = arg_xmx;
    }

    if(m_scratchPadConfig.defaultJavaXmx != m_activeConfig.defaultJavaXmx && !m_unsavedChanges)
    {
        m_unsavedChanges = true;
        emit unsavedChangesChanged();
    }
}

void AppConfigManager::setDefaultJavaBinary(const QString& arg_binary)
{
    if(arg_binary != m_scratchPadConfig.defaultJavaBinary)
    {
        m_scratchPadConfig.defaultJavaBinary = arg_binary;
    }

    if(m_scratchPadConfig.defaultJavaBinary != m_activeConfig.defaultJavaBinary && !m_unsavedChanges)
    {
        m_unsavedChanges = true;
        emit unsavedChangesChanged();
    }
}

void AppConfigManager::setDefaultJavaArgs(const QStringList& arg_args)
{
    if(arg_args != m_scratchPadConfig.defaultJavaArgs)
    {
        m_scratchPadConfig.defaultJavaArgs = arg_args;
    }

    if(m_scratchPadConfig.defaultJavaArgs != m_activeConfig.defaultJavaArgs && !m_unsavedChanges)
    {
        m_unsavedChanges = true;
        emit unsavedChangesChanged();
    }
}

void AppConfigManager::setServersPath(const QString &arg_path)
{
    if(arg_path != m_scratchPadConfig.serversPath)
    {
        m_scratchPadConfig.serversPath = arg_path;
    }

    if(m_scratchPadConfig.serversPath != m_activeConfig.serversPath && !m_unsavedChanges)
    {
        m_unsavedChanges = true;
        emit unsavedChangesChanged();
    }
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
AppConfigManager::AppConfigManager(QObject *argp_parent)
    : QObject(argp_parent) {}