//---------------------------------------------------------------------------
// Filename: SettingsManager.h
// Author: Charles Bassani
// Description: Handles the apps configuration settings
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QUrl>

#include "../core/AppSettings.h"
#include "../core/DefaultsSettings.h"
#include "../core/HomePageSettings.h"
#include "../core/NetworkSettings.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QWindow;
class DesktopSettingsHandler;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class SettingsManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(AppSettings* appSettings READ appSettings CONSTANT)
    Q_PROPERTY(DefaultsSettings* defaultsSettings READ defaultsSettings CONSTANT)
    Q_PROPERTY(HomePageSettings* homePageSettings READ homePageSettings CONSTANT)
    Q_PROPERTY(NetworkSettings* networkSettings READ networkSettings CONSTANT)
    Q_PROPERTY(bool startupSupported READ startupSupported CONSTANT)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    SettingsManager(const SettingsManager&) = delete;
    SettingsManager(SettingsManager&&) = delete;
    SettingsManager& operator=(const SettingsManager&) = delete;
    SettingsManager& operator=(SettingsManager&&) = delete;
    static SettingsManager& instance();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE bool saveAppSettings();
    //Writes the choice without announcing saved settings, which would drop
    //the edits on the settings page
    Q_INVOKABLE bool saveShowClients(bool arg_show);
    Q_INVOKABLE bool saveDefaultsSettings();
    Q_INVOKABLE bool saveHomePageSettings();
    Q_INVOKABLE bool saveNetworkSettings();
    Q_INVOKABLE bool hideToTray();

    //Hides the window while a client runs, when the user chose that
    Q_INVOKABLE void setPlaying(bool arg_playing);
    Q_INVOKABLE QUrl localFileUrl(const QString& arg_path) const;
    Q_INVOKABLE QString localFilePath(const QUrl& arg_url) const;
    bool startupSupported() const;
    void attachWindow(QWindow* argp_window);

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    bool init();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    AppSettings* appSettings();
    DefaultsSettings* defaultsSettings();
    HomePageSettings* homePageSettings();
    NetworkSettings* networkSettings();

private:
    //---------------------------------------------------------------------------
    // Private Constructors/Destructor
    //---------------------------------------------------------------------------
    explicit SettingsManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    AppSettings m_appSettings;
    DefaultsSettings m_defaultsSettings;
    HomePageSettings m_homePageSettings;
    NetworkSettings m_networkSettings;
    DesktopSettingsHandler* mp_desktopHandler = nullptr;
    bool m_savedLaunchOnBoot = false;
    QString m_savedServersDir;
    QString m_savedClientsDir;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void appSettingsSaved();
    void appSettingsSaveFailed();
    void defaultsSettingsSaved();
    void defaultsSettingsSaveFailed();
    void homePageSettingsSaved();
    void homePageSettingsSaveFailed();
    void networkSettingsSaved();
    void networkSettingsSaveFailed();
};
