//---------------------------------------------------------------------------
// Filename: SettingsManager.h
// Author: Charles Bassani
// Description: Handles the apps configuration settings
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

#include "../core/AppSettings.h"
#include "../core/DefaultsSettings.h"
#include "../core/HomePageSettings.h"
#include "../core/NetworkSettings.h"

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
    Q_INVOKABLE bool saveDefaultsSettings();
    Q_INVOKABLE bool saveHomePageSettings();
    Q_INVOKABLE bool saveNetworkSettings();

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void init();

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

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void appSettingsSaved();
    void appSettingsSaveFailed(const QString& arg_reason);
    void defaultsSettingsSaved();
    void defaultSettingsSaveFailed(const QString& arg_reason);
    void homePageSettingsSaved();
    void homePageSettingsSaveFailed(const QString& arg_reason);
    void networkSettingsSaved();
    void networkSettingsSaveFailed(const QString& arg_reason);

};
