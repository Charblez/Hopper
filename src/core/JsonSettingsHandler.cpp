//---------------------------------------------------------------------------
// Filename: JsonSettingsHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonSettingsHandler.h"
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>

#include "../core/AppSettings.h"
#include "../core/DefaultsSettings.h"
#include "../core/FileSystemStager.h"
#include "../core/HomePageSettings.h"
#include "../core/JsonUtils.h"
#include "../core/Logging.h"
#include "../core/NetworkSettings.h"
#include "../core/SecretStore.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SETTINGS_DIR "settings"
#define CURSEFORGE_SECRET_KEY "curseforge_api_key"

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

    //Migrate legacy plaintext CurseForge key out of app_settings.json into the OS keychain
    QString apiKey;
    QString secretError;
    const bool readOk = SecretStore::readSecret(QStringLiteral(CURSEFORGE_SECRET_KEY), apiKey, &secretError);
    if(!readOk)
        qCWarning(FS).noquote() << "Couldn't read CurseForge API key from OS keychain:" << secretError;

    if(obj.contains(CURSEFORGE_SECRET_KEY))
    {
        const QString legacyKey = obj.value(CURSEFORGE_SECRET_KEY).toString().trimmed();
        bool rewriteWithoutPlaintext = false;
        if(!legacyKey.isEmpty())
        {
            QString migrateError;
            if(SecretStore::writeSecret(QStringLiteral(CURSEFORGE_SECRET_KEY), legacyKey, &migrateError))
            {
                apiKey = legacyKey;
                rewriteWithoutPlaintext = true;
                qCInfo(FS) << "Migrated CurseForge API key from app_settings.json to the OS keychain";
            }
            else
            {
                apiKey = legacyKey;
                qCWarning(FS).noquote() << "Couldn't migrate CurseForge API key to the OS keychain;"
                                        << "leaving existing app_settings.json entry intact:" << migrateError;
            }
        }
        else
        {
            rewriteWithoutPlaintext = true;
        }

        if(rewriteWithoutPlaintext)
        {
            obj.remove(CURSEFORGE_SECRET_KEY);
            if(!mf_writeJsonFile("app_settings", obj))
                qCWarning(FS) << "Couldn't remove legacy CurseForge API key field from app_settings.json";
        }
    }

    arg_settings.setCurseForgeApiKey(apiKey);

    qCDebug(FS) << "Loaded app_settings.json";
    return true;
}

bool JsonSettingsHandler::saveAppSettings(const AppSettings &arg_settings)
{
    const QString apiKey = arg_settings.curseForgeApiKey().trimmed();
    QString secretError;
    if(!apiKey.isEmpty())
    {
        if(!SecretStore::writeSecret(QStringLiteral(CURSEFORGE_SECRET_KEY), apiKey, &secretError))
        {
            qCCritical(FS).noquote() << "Couldn't save CurseForge API key to OS keychain"
                                     << "(refusing to write plaintext to app_settings.json):" << secretError;
            return false;
        }
    }
    else if(SecretStore::isAvailable())
    {
        if(!SecretStore::removeSecret(QStringLiteral(CURSEFORGE_SECRET_KEY), &secretError))
        {
            qCWarning(FS).noquote() << "Couldn't remove CurseForge API key from OS keychain:" << secretError;
            return false;
        }
    }

    QJsonObject obj;

    obj.insert("active_theme", arg_settings.activeTheme());
    obj.insert("servers_dir", arg_settings.serversDir());
    obj.insert("minimize_to_tray", arg_settings.minimizeToTray());
    obj.insert("detach_server_on_close", arg_settings.detachServersOnClose());
    obj.insert("launch_on_system_boot", arg_settings.launchOnSystemBoot());
    obj.insert("console_lines_buffer_limit", arg_settings.consoleLinesBufferLimit());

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

bool JsonSettingsHandler::backupSettingsFile(const QString& arg_fileName, QString* argp_backupPath)
{
    if(argp_backupPath) argp_backupPath->clear();
    const QString path = settingsFilePath(arg_fileName);
    const QFileInfo info(path);
    if(!info.exists() || !info.isFile()) return true;

    const QString stamp = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"));
    QString backupPath = path + QLatin1Char('.') + stamp + QStringLiteral(".corrupt.bak");
    for(int suffix = 1; QFileInfo::exists(backupPath); ++suffix)
        backupPath = path + QLatin1Char('.') + stamp + QLatin1Char('-') + QString::number(suffix) + QStringLiteral(".corrupt.bak");

    if(!QFile::copy(path, backupPath))
    {
        qCCritical(FS).noquote() << "Couldn't back up unreadable settings file" << path << "to" << backupPath;
        return false;
    }

#ifndef Q_OS_WIN
    QFile::setPermissions(backupPath, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
#endif
    if(argp_backupPath) *argp_backupPath = backupPath;
    qCWarning(FS).noquote() << "Backed up unreadable/corrupted settings file" << path << "to" << backupPath;
    return true;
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

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll(), &parseError);
    jsonFile.close();

    if(parseError.error != QJsonParseError::NoError)
    {
        qCCritical(FS).noquote() << arg_fileName + ".json failed to parse:" << parseError.errorString();
        return QJsonObject();
    }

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
