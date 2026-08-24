//---------------------------------------------------------------------------
// Filename: JsonSettingsHandler.h
// Author: Charles Bassani
// Description: Handles saving and retrieving themes to and from the
//              filesystem via json objects
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>
#include <QJsonObject>

#include "../core/AppSettings.h"
#include "../core/DefaultsSettings.h"
#include "../core/HomePageSettings.h"
#include "../core/NetworkSettings.h"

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
    static void mf_ensureSettingsDir();
    static QJsonObject mf_checkJsonFile(const QString& arg_fileName, const QStringList& arg_keys);
};

