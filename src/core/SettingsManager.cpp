//---------------------------------------------------------------------------
// Filename: SettingsManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SettingsManager.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>

#include "../core/JsonSettingsHandler.h"
#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
SettingsManager &SettingsManager::instance()
{
    static SettingsManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
bool SettingsManager::saveAppSettings()
{
    bool ret = JsonSettingsHandler::saveAppSettings(m_appSettings);
    ret ? emit appSettingsSaved() : emit appSettingsSaveFailed();
    return ret;
}

bool SettingsManager::saveDefaultsSettings()
{
    bool ret = JsonSettingsHandler::saveDefaultsSettings(m_defaultsSettings);
    ret ? emit defaultsSettingsSaved() : emit defaultsSettingsSaveFailed();
    return ret;
}

bool SettingsManager::saveHomePageSettings()
{
    bool ret = JsonSettingsHandler::saveHomePageSettings(m_homePageSettings);
    ret ? emit homePageSettingsSaved() : emit homePageSettingsSaveFailed();
    return ret;
}

bool SettingsManager::saveNetworkSettings()
{
    bool ret = JsonSettingsHandler::saveNetworkSettings(m_networkSettings);
    ret ? emit networkSettingsSaved() : emit networkSettingsSaveFailed();
    return ret;
}


//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void SettingsManager::init()
{
    if(!JsonSettingsHandler::loadAppSettings(m_appSettings))
    {
        qCWarning(CORE) << "Failed to load app_settings.json. "
                           "Attempting to regenerate with defaults";


        m_appSettings.setActiveTheme("default");
        m_appSettings.setServersDir(QCoreApplication::applicationDirPath() + "/servers");
        m_appSettings.setMinimizeToTray(false);
        m_appSettings.setDetachServersOnClose(false);
        m_appSettings.setLaunchOnSystemBoot(false);
        m_appSettings.setConsoleLinesBufferLimit(1000);

        if(!JsonSettingsHandler::saveAppSettings(m_appSettings))
        {
            qCFatal(CORE) << "Couldn't regenerate app_settings.json with defaults";
            return;
        }
    }

    if(!JsonSettingsHandler::loadDefaultsSettings(m_defaultsSettings))
    {
        qCWarning(CORE) << "Failed to load defaults_settings.json. "
                           "Attempting to regenerate with defaults";


        m_defaultsSettings.setJavaXms(1024);
        m_defaultsSettings.setJavaXmx(2048);
        m_defaultsSettings.setJavaBinary("java");
        m_defaultsSettings.setJavaArgs({});

        if(!JsonSettingsHandler::saveDefaultsSettings(m_defaultsSettings))
        {
            qCFatal(CORE) << "Couldn't regenerate defaults_settings.json with defaults";
            return;
        }
    }

    if(!JsonSettingsHandler::loadHomePageSettings(m_homePageSettings))
    {
        qCWarning(CORE) << "Failed to load app_settings.json. "
                           "Attempting to regenerate with defaults";


        m_homePageSettings.setCardSize(HomePageSettings::MEDIUM);
        m_homePageSettings.setSortDirection(HomePageSettings::ASCENDING);
        m_homePageSettings.setSortMode(HomePageSettings::ALPHABETICAL);

        if(!JsonSettingsHandler::saveHomePageSettings(m_homePageSettings))
        {
            qCFatal(CORE) << "Couldn't regenerate home_page_settings.json with defaults";
            return;
        }
    }

    if(!JsonSettingsHandler::loadNetworkSettings(m_networkSettings))
    {
        qCWarning(CORE) << "Failed to load network_settings.json. "
                           "Attempting to regenerate with defaults";


        m_networkSettings.setConcurrentOperations(6);

        if(!JsonSettingsHandler::saveNetworkSettings(m_networkSettings))
        {
            qCFatal(CORE) << "Couldn't regenerate network_settings.json with defaults";
            return;
        }
    }
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
AppSettings* SettingsManager::appSettings() { return &m_appSettings; }
DefaultsSettings* SettingsManager::defaultsSettings() { return &m_defaultsSettings; }
HomePageSettings* SettingsManager::homePageSettings() { return &m_homePageSettings; }
NetworkSettings* SettingsManager::networkSettings() { return &m_networkSettings; }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
SettingsManager::SettingsManager(QObject *argp_parent)
    : QObject(argp_parent) {}