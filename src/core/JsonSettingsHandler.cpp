//---------------------------------------------------------------------------
// Filename: JsonSettingsHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonSettingsHandler.h"
//---------------------------------------------------------------------------

#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "../core/JsonUtils.h"
#include "../core/Logging.h"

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

    //Optional, so settings files written before it existed still load
    arg_settings.setCurseForgeApiKey(obj.value("curseforge_api_key").toString());

    qCDebug(FS) << "Loaded app_settings.json";
    return true;
}

bool JsonSettingsHandler::saveAppSettings(const AppSettings &arg_settings)
{
    //Ensure files
    mf_ensureSettingsDir();

    QFile jsonFile(settingsFilePath("app_settings"));

    if(!jsonFile.open(QIODevice::WriteOnly))
    {
        qCCritical(FS).noquote() << "Cannot open app_settings.json for writing";
        return false;
    }

    QJsonDocument doc;
    QJsonObject obj;

    obj.insert("active_theme", arg_settings.activeTheme());
    obj.insert("servers_dir", arg_settings.serversDir());
    obj.insert("minimize_to_tray", arg_settings.minimizeToTray());
    obj.insert("detach_server_on_close", arg_settings.detachServersOnClose());
    obj.insert("launch_on_system_boot", arg_settings.launchOnSystemBoot());
    obj.insert("console_lines_buffer_limit", arg_settings.consoleLinesBufferLimit());
    obj.insert("curseforge_api_key", arg_settings.curseForgeApiKey());

    doc.setObject(obj);

    const QByteArray bytes = doc.toJson();
    if(jsonFile.write(bytes) != bytes.size() || !jsonFile.flush())
    {
        jsonFile.close();
        qCCritical(FS) << "Couldn't write to app_settings.json" << jsonFile.errorString();
        return false;
    }

    jsonFile.close();
    qCDebug(FS).noquote() << "Wrote data to app_settings.json";
    return true;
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
    //Ensure files
    mf_ensureSettingsDir();

    QFile jsonFile(settingsFilePath("defaults_settings"));

    if(!jsonFile.open(QIODevice::WriteOnly))
    {
        qCCritical(FS).noquote() << "Cannot open defaults_settings.json for writing";
        return false;
    }

    QJsonDocument doc;
    QJsonObject obj;

    obj.insert("java_xms", arg_settings.javaXms());
    obj.insert("java_xmx", arg_settings.javaXmx());
    obj.insert("java_binary", arg_settings.javaBinary());
    obj.insert("java_args", arg_settings.javaArgs());

    doc.setObject(obj);

    const QByteArray bytes = doc.toJson();
    if(jsonFile.write(bytes) != bytes.size() || !jsonFile.flush())
    {
        jsonFile.close();
        qCCritical(FS) << "Couldn't write to defaults_settings.json";
        return false;
    }

    jsonFile.close();
    qCDebug(FS).noquote() << "Wrote data to defaults_settings.json";
    return true;
}

bool JsonSettingsHandler::loadHomePageSettings(HomePageSettings &arg_settings)
{
    QStringList requiredKeys = {
        "card_size", "sort_direction", "sort_mode"
    };

    QJsonObject obj = mf_checkJsonFile("home_page_settings", requiredKeys);

    if(obj.isEmpty()) return false;

    arg_settings.setCardSize((HomePageSettings::eCardSizes)obj.value("card_size").toInt());
    arg_settings.setSortDirection((HomePageSettings::eSortDirection)obj.value("sort_direction").toInt());
    arg_settings.setSortMode((HomePageSettings::eSortMode)obj.value("sort_mode").toInt());

    qCDebug(FS) << "Loaded home_page_settings.json";
    return true;
}

bool JsonSettingsHandler::saveHomePageSettings(const HomePageSettings &arg_settings)
{
    //Ensure files
    mf_ensureSettingsDir();

    QFile jsonFile(settingsFilePath("home_page_settings"));

    if(!jsonFile.open(QIODevice::WriteOnly))
    {
        qCCritical(FS).noquote() << "Cannot open home_page_settings.json for writing";
        return false;
    }

    QJsonDocument doc;
    QJsonObject obj;

    obj.insert("card_size", arg_settings.cardSize());
    obj.insert("sort_direction", arg_settings.sortDirection());
    obj.insert("sort_mode", arg_settings.sortMode());

    doc.setObject(obj);

    const QByteArray bytes = doc.toJson();
    if(jsonFile.write(bytes) != bytes.size() || !jsonFile.flush())
    {
        jsonFile.close();
        qCCritical(FS) << "Couldn't write to home_page_settings.json";
        return false;
    }

    jsonFile.close();
    qCDebug(FS).noquote() << "Wrote data to home_page_settings.json";
    return true;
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
    //Ensure files
    mf_ensureSettingsDir();

    QFile jsonFile(settingsFilePath("network_settings"));

    if(!jsonFile.open(QIODevice::WriteOnly))
    {
        qCCritical(FS).noquote() << "Cannot open network_settings.json for writing";
        return false;
    }

    QJsonDocument doc;
    QJsonObject obj;

    obj.insert("concurrent_operations", arg_settings.concurrentOperations());

    doc.setObject(obj);

    const QByteArray bytes = doc.toJson();
    if(jsonFile.write(bytes) != bytes.size() || !jsonFile.flush())
    {
        jsonFile.close();
        qCCritical(FS) << "Couldn't write to network_settings.json";
        return false;
    }

    jsonFile.close();
    qCDebug(FS).noquote() << "Wrote data to network_settings.json";
    return true;
}


QString JsonSettingsHandler::settingsFilePath(const QString& arg_path)
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return QDir::cleanPath(base + "/settings/" + arg_path + ".json");
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void JsonSettingsHandler::mf_ensureSettingsDir()
{
    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    QDir configDir(baseDir.filePath("settings"));

    if(!configDir.exists())
    {
        configDir.mkpath(".");
        qCWarning(CORE) << "Settings dir missing. Recreated";
    }
}

QJsonObject JsonSettingsHandler::mf_checkJsonFile(const QString &arg_fileName, const QStringList& arg_keys)
{
    //Ensure Files
    mf_ensureSettingsDir();

    QFile jsonFile(settingsFilePath(arg_fileName));

    if(!jsonFile.open(QIODevice::ReadOnly))
    {
        jsonFile.close();
        qCCritical(FS).noquote() << arg_fileName + ".json for reading";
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
