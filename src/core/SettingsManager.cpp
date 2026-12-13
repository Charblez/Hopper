//---------------------------------------------------------------------------
// Filename: SettingsManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SettingsManager.h"
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include "DesktopSettingsHandler.h"
#include "../server/ServerManager.h"
#include <QFileInfo>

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
    const QString directory = m_appSettings.serversDir();
    if(directory != m_savedServersDir
       && (!ServerManager::instance().canChangeServersDirectory()
           || !QDir::isAbsolutePath(directory) || !QDir().mkpath(directory)
           || !QFileInfo(directory).isWritable()))
    {
        emit appSettingsSaveFailed();
        return false;
    }
    if(m_appSettings.launchOnSystemBoot() != m_savedLaunchOnBoot
       && !DesktopSettingsHandler::setLaunchOnLogin(m_appSettings.launchOnSystemBoot()))
    {
        emit appSettingsSaveFailed();
        return false;
    }
    bool ret = JsonSettingsHandler::saveAppSettings(m_appSettings);
    if(ret)
    {
        m_savedLaunchOnBoot = m_appSettings.launchOnSystemBoot();
        m_savedServersDir = directory;
    }
    else if(m_appSettings.launchOnSystemBoot() != m_savedLaunchOnBoot)
        DesktopSettingsHandler::setLaunchOnLogin(m_savedLaunchOnBoot);
    ret ? emit appSettingsSaved() : emit appSettingsSaveFailed();
    return ret;
}

bool SettingsManager::saveDefaultsSettings()
{
    if(m_defaultsSettings.javaXms() < 512 || m_defaultsSettings.javaXmx() < m_defaultsSettings.javaXms())
    {
        emit defaultsSettingsSaveFailed();
        return false;
    }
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
bool SettingsManager::init()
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
            qCCritical(CORE) << "Couldn't regenerate app_settings.json with defaults";
            return false;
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
            qCCritical(CORE) << "Couldn't regenerate defaults_settings.json with defaults";
            return false;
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
            qCCritical(CORE) << "Couldn't regenerate home_page_settings.json with defaults";
            return false;
        }
    }

    if(!JsonSettingsHandler::loadNetworkSettings(m_networkSettings))
    {
        qCWarning(CORE) << "Failed to load network_settings.json. "
                           "Attempting to regenerate with defaults";


        m_networkSettings.setConcurrentOperations(6);

        if(!JsonSettingsHandler::saveNetworkSettings(m_networkSettings))
        {
            qCCritical(CORE) << "Couldn't regenerate network_settings.json with defaults";
            return false;
        }
    }
    m_savedLaunchOnBoot = m_appSettings.launchOnSystemBoot();
    m_savedServersDir = m_appSettings.serversDir();
    return true;
}

bool SettingsManager::startupSupported() const { return DesktopSettingsHandler::startupSupported(); }

void SettingsManager::attachWindow(QWindow* window)
{
    if(!m_desktopHandler)
    {
        m_desktopHandler = new DesktopSettingsHandler(this);
        connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this]() {
            delete m_desktopHandler;
            m_desktopHandler = nullptr;
        });
    }
    m_desktopHandler->attachWindow(window);
}

bool SettingsManager::hideToTray()
{
    return m_appSettings.minimizeToTray() && m_desktopHandler && m_desktopHandler->hideToTray();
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
    : QObject(argp_parent)
{
    // Member QObjects must follow the manager during the startup handoff.
    m_appSettings.setParent(this);
    m_defaultsSettings.setParent(this);
    m_homePageSettings.setParent(this);
    m_networkSettings.setParent(this);
}
