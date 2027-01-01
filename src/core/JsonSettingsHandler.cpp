//---------------------------------------------------------------------------
// Filename: JsonSettingsHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonSettingsHandler.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFile>
#include <QJsonDocument>

#include "../core/AppSettings.h"
#include "../core/DefaultsSettings.h"
#include "../core/FileSystemStager.h"
#include "../core/HomePageSettings.h"
#include "../core/JsonUtils.h"
#include "../core/Logging.h"
#include "../core/NetworkSettings.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SETTINGS_DIR "settings"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool JsonSettingsHandler::loadAppSettings(AppSettings &arg_settings)
{
    //Check to make sure all values are present
    QStringList requiredKeys = {
        "active_theme", "servers_dir", "minimize_to_tray", "detach_server_on_close",
        "launch_on_system_boot", "console_lines_buffer_limit"
    };

    QJsonObject obj = mf_checkJsonFile("app_settings", requiredKeys);

    if(obj.isEmpty()) return false;

    arg_settings.setActiveTheme(obj.value("active_theme").toString());
    arg_settings.setServersDir(obj.value("servers_dir").toString());
    arg_settings.setMinimizeToTray(obj.value("minimize_to_tray").toBool());
    arg_settings.setDetachServersOnClose(obj.value("detach_server_on_close").toBool());
    arg_settings.setLaunchOnSystemBoot(obj.value("launch_on_system_boot").toBool());
    arg_settings.setConsoleLinesBufferLimit(obj.value("console_lines_buffer_limit").toInt());

    //Optional, so settings files written before they existed still load
    arg_settings.setCurseForgeApiKey(obj.value("curseforge_api_key").toString());
    const QString clientsDir = obj.value("clients_dir").toString();
    arg_settings.setClientsDir(clientsDir.isEmpty() ? arg_settings.defaultClientsDir() : clientsDir);
    arg_settings.setHideWhilePlaying(obj.value("hide_while_playing").toBool());
    arg_settings.setShowClients(obj.value("show_clients").toBool());

    qCDebug(FS) << "Loaded app_settings.json";
    return true;
}

bool JsonSettingsHandler::saveAppSettings(const AppSettings &arg_settings)
{
    QJsonObject obj;

    obj.insert("active_theme", arg_settings.activeTheme());
    obj.insert("servers_dir", arg_settings.serversDir());
    obj.insert("minimize_to_tray", arg_settings.minimizeToTray());
    obj.insert("detach_server_on_close", arg_settings.detachServersOnClose());
    obj.insert("launch_on_system_boot", arg_settings.launchOnSystemBoot());
    obj.insert("console_lines_buffer_limit", arg_settings.consoleLinesBufferLimit());
    obj.insert("clients_dir", arg_settings.clientsDir());
    obj.insert("hide_while_playing", arg_settings.hideWhilePlaying());
    obj.insert("show_clients", arg_settings.showClients());
    obj.insert("curseforge_api_key", arg_settings.curseForgeApiKey());

    return mf_writeJsonFile("app_settings", obj);
}

bool JsonSettingsHandler::loadDefaultsSettings(DefaultsSettings &arg_settings)
{
    QStringList requiredKeys = {
        "java_xms", "java_xmx", "java_binary", "java_args"
    };

    QJsonObject obj = mf_checkJsonFile("defaults_settings", requiredKeys);

    if(obj.isEmpty()) return false;

    arg_settings.setJavaXms(obj.value("java_xms").toInt());
    arg_settings.setJavaXmx(obj.value("java_xmx").toInt());
    arg_settings.setJavaBinary(obj.value("java_binary").toString());
    arg_settings.setJavaArgs(obj.value("java_args").toString());

    qCDebug(FS) << "Loaded defaults_settings.json";
    return true;
}

bool JsonSettingsHandler::saveDefaultsSettings(const DefaultsSettings &arg_settings)
{
    QJsonObject obj;

    obj.insert("java_xms", arg_settings.javaXms());
    obj.insert("java_xmx", arg_settings.javaXmx());
    obj.insert("java_binary", arg_settings.javaBinary());
    obj.insert("java_args", arg_settings.javaArgs());

    return mf_writeJsonFile("defaults_settings", obj);
}

bool JsonSettingsHandler::loadHomePageSettings(HomePageSettings &arg_settings)
{
    QStringList requiredKeys = {
        "card_size", "sort_direction", "sort_mode"
    };

    QJsonObject obj = mf_checkJsonFile("home_page_settings", requiredKeys);

    if(obj.isEmpty()) return false;

    arg_settings.setCardSize(static_cast<HomePageSettings::eCardSizes>(obj.value("card_size").toInt()));
    arg_settings.setSortDirection(static_cast<HomePageSettings::eSortDirection>(obj.value("sort_direction").toInt()));
    arg_settings.setSortMode(static_cast<HomePageSettings::eSortMode>(obj.value("sort_mode").toInt()));

    qCDebug(FS) << "Loaded home_page_settings.json";
    return true;
}

bool JsonSettingsHandler::saveHomePageSettings(const HomePageSettings &arg_settings)
{
    QJsonObject obj;

    obj.insert("card_size", arg_settings.cardSize());
    obj.insert("sort_direction", arg_settings.sortDirection());
    obj.insert("sort_mode", arg_settings.sortMode());

    return mf_writeJsonFile("home_page_settings", obj);
}

bool JsonSettingsHandler::loadNetworkSettings(NetworkSettings &arg_settings)
{
    QStringList requiredKeys = {
        "concurrent_operations"
    };

    QJsonObject obj = mf_checkJsonFile("network_settings", requiredKeys);

    if(obj.isEmpty()) return false;

    arg_settings.setConcurrentOperations(obj.value("concurrent_operations").toInt());

    qCDebug(FS) << "Loaded network_settings.json";
    return true;
}

bool JsonSettingsHandler::saveNetworkSettings(const NetworkSettings &arg_settings)
{
    QJsonObject obj;

    obj.insert("concurrent_operations", arg_settings.concurrentOperations());

    return mf_writeJsonFile("network_settings", obj);
}

QString JsonSettingsHandler::settingsFilePath(const QString& arg_path)
{
    return QDir::cleanPath(FileSystemStager::directoryPath(SETTINGS_DIR) + "/" + arg_path + ".json");
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool JsonSettingsHandler::mf_writeJsonFile(const QString& arg_fileName, const QJsonObject& arg_object)
{
    FileSystemStager::ensureDirectory(SETTINGS_DIR);

    QString error;
    if(!JsonUtils::writeObject(settingsFilePath(arg_fileName), arg_object, &error))
    {
        qCCritical(FS).noquote() << "Couldn't write to" << arg_fileName + ".json:" << error;
        return false;
    }

    qCDebug(FS).noquote() << "Wrote data to" << arg_fileName + ".json";
    return true;
}

QJsonObject JsonSettingsHandler::mf_checkJsonFile(const QString &arg_fileName, const QStringList& arg_keys)
{
    FileSystemStager::ensureDirectory(SETTINGS_DIR);

    QFile jsonFile(settingsFilePath(arg_fileName));

    if(!jsonFile.open(QIODevice::ReadOnly))
    {
        qCCritical(FS).noquote() << "Couldn't open" << arg_fileName + ".json for reading:" << jsonFile.errorString();
        return QJsonObject();
    }

    QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
    jsonFile.close();

    if(doc.isEmpty())
    {
        qCCritical(FS).noquote() << arg_fileName + ".json contained an empty document";
        return QJsonObject();
    }

    if(!doc.isObject())
    {
        qCCritical(FS) <<  arg_fileName + ".json root is not an object";
        return QJsonObject();
    }

    QJsonObject obj = doc.object();

    for(const QString &key : arg_keys)
    {
        if(!obj.contains(key) || obj.value(key).isNull())
        {
            qCCritical(FS) << arg_fileName + ".json invalid: Missing key -> " << key;
            return QJsonObject();
        }
    }

    return obj;
}
