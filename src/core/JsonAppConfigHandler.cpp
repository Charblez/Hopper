//---------------------------------------------------------------------------
// Filename: JsonAppConfigHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonAppConfigHandler.h"
//---------------------------------------------------------------------------

#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool JsonAppConfigHandler::loadAppConfig(AppConfig &arg_config, QString* argp_msg)
{
    //Ensure Files
    mf_ensureConfigDir();

    QFile jsonFile(appConfigFilePath());

    if(!jsonFile.open(QIODevice::ReadOnly))
    {
        jsonFile.close();
        if(argp_msg) *argp_msg = "Couldn't Open Config";
        qCCritical(FS).noquote() << "Couldn't open app_config.json for reading";
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
    jsonFile.close();

    if(doc.isEmpty())
    {
        if(argp_msg) *argp_msg = "Config Empty";
        qCCritical(FS).noquote() << "app_config.json contained an empty document";
        return false;
    }

    if(!doc.isObject())
    {
        if(argp_msg) *argp_msg = "Config Corrupted";
        qCCritical(FS) << "app_config.json root is not an object";
        return false;
    }

    QJsonObject obj = doc.object();

    //Check to make sure all values are present
    QStringList requiredKeys = {
        "active_theme", "default_java_xms", "default_java_xmx", "default_java_binary",
        "default_java_args", "servers_dir", "home_page_card_size", "home_page_sort_dir",
        "home_page_sort_mode"
    };

    for(const QString &key : requiredKeys)
    {
        if(!obj.contains(key) || obj.value(key).isNull())
        {
            if(argp_msg) *argp_msg = "Config Corrupted";
            qCCritical(FS) << "app_config.json invalid: Missing key -> " << key;
            return false;
        }
    }

    if(!obj.value("default_java_args").isArray())
    {
        if(argp_msg) *argp_msg = "Config Corrupted";
        qCCritical(FS) << "app_config.json default java args value is not an array";
        return false;
    }

    arg_config.defaultJavaArgs.clear();
    for(const QJsonValue& val : obj.value("default_java_args").toArray())
    {
        arg_config.defaultJavaArgs.append(val.toString());
    }

    arg_config.activeTheme = obj.value("active_theme").toString();
    arg_config.defaultJavaXms = obj.value("default_java_xms").toInt();
    arg_config.defaultJavaXmx = obj.value("default_java_xmx").toInt();
    arg_config.defaultJavaBinary = obj.value("default_java_binary").toString();
    arg_config.serversDir = obj.value("servers_dir").toString();
    arg_config.homePageCardSize = obj.value("home_page_card_size").toInt();
    arg_config.homePageSortDir = obj.value("home_page_sort_dir").toInt();
    arg_config.homePageSortMode = obj.value("home_page_sort_mode").toInt();

    qCDebug(FS) << "Loaded app_config.json";
    return true;
}

bool JsonAppConfigHandler::saveAppConfig(const AppConfig &arg_config, QString* argp_msg)
{
    //Ensure files
    mf_ensureConfigDir();

    QFile jsonFile(appConfigFilePath());

    if(!jsonFile.open(QIODevice::WriteOnly))
    {
        if(argp_msg) *argp_msg = "Couldn't Open Config";
        qCCritical(FS).noquote() << "Cannot open app_config.json for writing";
        return false;
    }

    QJsonDocument doc;
    QJsonObject obj;

    obj.insert("active_theme", arg_config.activeTheme);
    obj.insert("default_java_xms", arg_config.defaultJavaXms);
    obj.insert("default_java_xmx", arg_config.defaultJavaXmx);
    obj.insert("default_java_binary", arg_config.defaultJavaBinary);
    obj.insert("default_java_args", QJsonArray::fromStringList(arg_config.defaultJavaArgs));
    obj.insert("servers_dir", arg_config.serversDir.absolutePath());
    obj.insert("home_page_card_size", arg_config.homePageCardSize);
    obj.insert("home_page_sort_dir", arg_config.homePageSortDir);
    obj.insert("home_page_sort_mode", arg_config.homePageSortMode);

    doc.setObject(obj);

    if(jsonFile.write(doc.toJson()) == -1)
    {
        jsonFile.close();
        if(argp_msg) *argp_msg = "Couldn't Save Config";
        qCCritical(FS) << "Couldn't write app config data to app_config.json";
        return false;
    }

    jsonFile.close();
    qCDebug(FS).noquote() << "Wrote app config data to app_config.json";
    return true;
}

QString JsonAppConfigHandler::appConfigFilePath()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return QDir::cleanPath(base + "/config/app_config.json");
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void JsonAppConfigHandler::mf_ensureConfigDir()
{
    QDir baseDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    QDir configDir(baseDir.filePath("config"));

    if(!configDir.exists())
    {
        configDir.mkpath(".");
        qCWarning(CORE) << "Config dir missing. Recreated";
    }
}
