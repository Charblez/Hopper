#include "JsonAppConfigHandler.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "src/core/FileSystemValidator.h"
#include "src/core/Logging.h"

JsonAppConfigHandler::JsonAppConfigHandler(QObject* argp_parent)
    : QObject(argp_parent) {}

void JsonAppConfigHandler::loadAppConfig(AppConfig &arg_config)
{
    //Ensure Files
    FileSystemValidator::ensureConfigDir();

    QFile jsonFile(QCoreApplication::applicationDirPath() + "/config/app_config.json");

    if(!jsonFile.open(QIODevice::ReadOnly))
    {
        qCCritical(THEME).noquote() << "Couldn't open app_config.json for reading";
        jsonFile.close();
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
    if(!doc.isObject())
    {
        qCCritical(THEME) << "app_config.json root is not an object";
        jsonFile.close();
        return;
    }

    QJsonObject obj = doc.object();

    //Check to make sure all values are present
    QStringList requiredKeys = {
        "active_theme", "default_java_xms", "default_java_xmx", "default_java_binary",
        "default_java_args"
    };

    for(const QString &key : requiredKeys)
    {
        if(!obj.contains(key) || obj.value(key).isNull())
        {
            qCWarning(THEME) << "app_config.json invalid: Missing key -> " << key;
            jsonFile.close();
            return;
        }
    }

    if(!obj.value("default_java_args").isArray())
    {
        qCCritical(THEME) << "app_config.json default java args value is not an array";
        jsonFile.close();
        return;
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

    qCDebug(CORE) << "Loaded app config";
}

bool JsonAppConfigHandler::saveAppConfig(const AppConfig &arg_config)
{
    //Ensure files
    FileSystemValidator::ensureConfigDir();


    QFile jsonFile(QCoreApplication::applicationDirPath() + "/config/app_config.json");
    if(!jsonFile.open(QIODevice::WriteOnly))
    {
        qCCritical(THEME).noquote() << "Cannot open app_config.json for writing";
        return false;
    }

    QJsonDocument doc;
    QJsonObject obj;

    obj.insert("active_theme", arg_config.activeTheme);
    obj.insert("default_java_xms", arg_config.defaultJavaXms);
    obj.insert("default_java_xmx", arg_config.defaultJavaXmx);
    obj.insert("default_java_binary", arg_config.defaultJavaBinary);

    QJsonArray arr;

    for(const QString& val : arg_config.defaultJavaArgs)
    {
        arr.append(val);
    }

    obj.insert("default_java_args", arr);

    doc.setObject(obj);

    if(!jsonFile.write(doc.toJson()))
    {
        jsonFile.close();
        qCCritical(THEME) << "Couldn't write data to app_config.json";
        return false;
    }

    jsonFile.close();
    qCDebug(THEME).noquote() << "Wrote data to app_config.json";
    return true;
}
