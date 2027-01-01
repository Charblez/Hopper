//---------------------------------------------------------------------------
// Filename: JsonSettingsHandler.h
// Author: Charles Bassani
// Description: Handles saving and retrieving settings to and from the
//              filesystem via json objects
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonObject>
#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class AppSettings;
class DefaultsSettings;
class HomePageSettings;
class NetworkSettings;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class JsonSettingsHandler
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static bool loadAppSettings(AppSettings& arg_settings);
    static bool saveAppSettings(const AppSettings& arg_settings);

    static bool loadDefaultsSettings(DefaultsSettings& arg_settings);
    static bool saveDefaultsSettings(const DefaultsSettings& arg_settings);

    static bool loadHomePageSettings(HomePageSettings& arg_settings);
    static bool saveHomePageSettings(const HomePageSettings& arg_settings);

    static bool loadNetworkSettings(NetworkSettings& arg_settings);
    static bool saveNetworkSettings(const NetworkSettings& arg_settings);

    static QString settingsFilePath(const QString& arg_path);

    //Copies an existing unreadable/corrupt settings file to a timestamped
    //backup before regeneration. Returns false if a regular file exists and
    //could not be copied (so callers refuse to overwrite it).
    static bool backupSettingsFile(const QString& arg_fileName, QString* argp_backupPath = nullptr);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static bool mf_writeJsonFile(const QString& arg_fileName, const QJsonObject& arg_object);
    static QJsonObject mf_checkJsonFile(const QString& arg_fileName, const QStringList& arg_keys);
};
