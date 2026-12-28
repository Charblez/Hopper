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

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static bool mf_writeJsonFile(const QString& arg_fileName, const QJsonObject& arg_object);
    static QJsonObject mf_checkJsonFile(const QString& arg_fileName, const QStringList& arg_keys);
};
