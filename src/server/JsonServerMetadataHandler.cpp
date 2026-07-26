//---------------------------------------------------------------------------
// Filename: JsonServerMetadataHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonServerMetadataHandler.h"
//---------------------------------------------------------------------------

#include "src/core/Logging.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>

#include "../flavor/FlavorInfo.h"
#include "../version/VersionInfo.h"
#include "../core/AppConfigManager.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool JsonServerMetadataHandler::saveMetadata(const Server &arg_server)
{
    //Store information to the metadata doc
    QJsonObject metadataObj;
    QJsonDocument metadataDoc;

    metadataObj.insert("server_name", arg_server.name());
    metadataObj.insert("version", arg_server.versionInfo().version);
    metadataObj.insert("release_type", arg_server.versionInfo().releaseType);
    metadataObj.insert("release_time", arg_server.versionInfo().releaseTime.toString(Qt::ISODate));
    metadataObj.insert("flavor", arg_server.flavorInfo().flavor);
    metadataObj.insert("build", arg_server.flavorInfo().build);
    metadataObj.insert("loader", arg_server.flavorInfo().loader);
    metadataObj.insert("installer", arg_server.flavorInfo().installer);
    metadataObj.insert("created_at", arg_server.createdAt().toString(Qt::ISODate));
    metadataObj.insert("java_binary", arg_server.javaBinary());
    metadataObj.insert("java_args", QJsonArray::fromStringList(arg_server.javaArgs()));
    metadataObj.insert("java_xms", arg_server.javaXms());
    metadataObj.insert("java_xmx", arg_server.javaXmx());
    metadataDoc.setObject(metadataObj);

    QFile metadataFile(arg_server.serverDir().filePath("metadata.json"));

    qDebug() << metadataFile.filesystemFileName();

    if(!metadataFile.open(QIODevice::WriteOnly))
    {
        qCDebug(SERVER) << "Couldn't open metadata file for writing:" << arg_server.name();
        return false;
    }

    if(metadataFile.write(metadataDoc.toJson()) == -1)
    {
        qCDebug(SERVER) << "Couldn't write metadata to file:" << arg_server.name();
        metadataFile.close();
        return false;
    }

    metadataFile.close();
    return true;
}

Server *JsonServerMetadataHandler::loadMetadata(const QString &arg_cleanedServerName)
{
    QDir serverDir = AppConfigManager::instance().serversDir().filePath(arg_cleanedServerName);
    QFile metadataFile(serverDir.filePath("metadata.json"));

    if(!metadataFile.open(QIODevice::ReadOnly))
    {
        qCCritical(SERVER) << "Couldn't open metadata file:" << arg_cleanedServerName;
        return nullptr;
    }

    QJsonDocument doc = QJsonDocument::fromJson(metadataFile.readAll());
    metadataFile.close();

    if(doc.isEmpty())
    {
        qCCritical(SERVER) << "metadata.json contained an empty document:" << arg_cleanedServerName;
        return nullptr;
    }

    if(!doc.isObject())
    {
        qCCritical(SERVER) << "metadata.json root is not an object:" << arg_cleanedServerName;
        return nullptr;
    }

    QJsonObject obj = doc.object();

    QStringList keys = {
        "server_name", "version", "release_type", "release_time", "flavor",
        "build", "loader", "installer", "created_at",
        "java_binary", "java_args", "java_xms", "java_xms"
    };

    for(const QString &key : keys)
    {
        if(!obj.contains(key) || obj.value(key).isNull())
        {
            qCCritical(SERVER) << "metadata.json invalid: Missing key -> " << key << ":" << arg_cleanedServerName;
            return nullptr;
        }
    }

    if(!obj.value("java_args").isArray())
    {
        qCCritical(SERVER) << "metadata.json java args value is not an array:" << arg_cleanedServerName;
        return nullptr;
    }

    VersionInfo vInfo;
    vInfo.version = obj.value("version").toString();
    vInfo.releaseType = static_cast<VersionInfo::eReleaseTypes>(obj.value("release_type").toInt());
    vInfo.releaseTime = QDateTime::fromString(obj.value("release_time").toString());

    FlavorInfo fInfo;
    fInfo.flavor = static_cast<FlavorInfo::eFlavors>(obj.value("flavor").toInt());
    fInfo.build = obj.value("build").toInt();
    fInfo.loader = obj.value("loader").toString();
    fInfo.installer = obj.value("installer").toString();

    Server* p_server = new Server;

    p_server->setName(obj.value("server_name").toString());
    p_server->setCreatedAt(QDateTime::fromString(obj.value("created_at").toString()));
    p_server->setVersionInfo(vInfo);
    p_server->setFlavorInfo(fInfo);
    p_server->setJavaXms(obj.value("java_xms").toInt());
    p_server->setJavaXmx(obj.value("java_xmx").toInt());
    p_server->setJavaBinary(obj.value("java_binary").toString());
    p_server->setServerDir(serverDir);

    QStringList javaArgs;
    for(const QJsonValue& val : obj.value("java_args").toArray())
    {
        javaArgs.append(val.toString());
    }
    p_server->setJavaArgs(javaArgs);

    return p_server;
}
