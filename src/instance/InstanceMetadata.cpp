//---------------------------------------------------------------------------
// Filename: InstanceMetadata.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "InstanceMetadata.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include "GameInstance.h"
#include "../core/JsonUtils.h"
#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString sf_nameKey(const GameInstance& arg_instance)
    {
        return arg_instance.isClient() ? "client_name" : "server_name";
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool InstanceMetadata::save(const GameInstance& arg_instance)
{
    QJsonObject metadataObj = arg_instance.extraMetadata();
    QJsonDocument metadataDoc;

    metadataObj.insert(sf_nameKey(arg_instance), arg_instance.name());
    metadataObj.insert("version", arg_instance.versionInfo().version);
    metadataObj.insert("release_type", arg_instance.versionInfo().releaseType);
    metadataObj.insert("release_time", arg_instance.versionInfo().releaseTime.toString(Qt::ISODate));
    metadataObj.insert("flavor", arg_instance.flavorInfo().flavor);
    metadataObj.insert("build", arg_instance.flavorInfo().build);
    metadataObj.insert("loader", arg_instance.flavorInfo().loader);
    metadataObj.insert("installer", arg_instance.flavorInfo().installer);
    metadataObj.insert("created_at", arg_instance.createdAt().toString(Qt::ISODate));
    metadataObj.insert("java_binary", arg_instance.javaBinary());
    metadataObj.insert("java_args", QJsonArray::fromStringList(arg_instance.javaArgs()));
    metadataObj.insert("java_xms", arg_instance.javaXms());
    metadataObj.insert("java_xmx", arg_instance.javaXmx());
    metadataObj.insert("favorited", arg_instance.favorited());
    metadataDoc.setObject(metadataObj);

    //Written atomically: an instance whose metadata can't be read is no longer listed
    QSaveFile metadataFile(arg_instance.dir().filePath("metadata.json"));

    if(!metadataFile.open(QIODevice::WriteOnly))
    {
        qCWarning(CORE) << "Couldn't open metadata file for writing:" << arg_instance.name()
                        << metadataFile.errorString();
        return false;
    }

    metadataFile.write(metadataDoc.toJson());
    if(!metadataFile.commit())
    {
        qCWarning(CORE) << "Couldn't write metadata to file:" << arg_instance.name()
                        << metadataFile.errorString();
        return false;
    }

    return true;
}

bool InstanceMetadata::load(const QDir& arg_dir, GameInstance& arg_instance)
{
    const QString folder = arg_dir.dirName();
    QFile metadataFile(arg_dir.filePath("metadata.json"));

    if(!metadataFile.open(QIODevice::ReadOnly))
    {
        qCCritical(CORE) << "Couldn't open metadata file:" << folder;
        return false;
    }

    QJsonDocument doc = QJsonDocument::fromJson(metadataFile.readAll());
    metadataFile.close();

    if(doc.isEmpty())
    {
        qCCritical(CORE) << "metadata.json contained an empty document:" << folder;
        return false;
    }

    if(!doc.isObject())
    {
        qCCritical(CORE) << "metadata.json root is not an object:" << folder;
        return false;
    }

    QJsonObject obj = doc.object();

    QStringList keys = {
        sf_nameKey(arg_instance), "version", "release_type", "release_time", "flavor",
        "build", "loader", "installer", "created_at",
        "java_binary", "java_args", "java_xms", "java_xmx", "favorited"
    };

    for(const QString &key : keys)
    {
        if(!obj.contains(key) || obj.value(key).isNull())
        {
            qCCritical(CORE) << "metadata.json invalid: Missing key -> " << key << ":" << folder;
            return false;
        }
    }

    VersionInfo vInfo;
    vInfo.version = obj.value("version").toString();
    vInfo.releaseType = static_cast<VersionInfo::eReleaseTypes>(obj.value("release_type").toInt());
    vInfo.releaseTime = QDateTime::fromString(obj.value("release_time").toString(), Qt::ISODate);

    FlavorInfo fInfo;
    fInfo.flavor = static_cast<FlavorInfo::eFlavors>(obj.value("flavor").toInt());
    fInfo.build = obj.value("build").toInt();
    fInfo.loader = obj.value("loader").toString();
    fInfo.installer = obj.value("installer").toString();

    arg_instance.setName(obj.value(sf_nameKey(arg_instance)).toString());
    arg_instance.setCreatedAt(QDateTime::fromString(obj.value("created_at").toString(), Qt::ISODate));
    arg_instance.setVersionInfo(vInfo);
    arg_instance.setFlavorInfo(fInfo);
    arg_instance.setJavaXms(obj.value("java_xms").toInt());
    arg_instance.setJavaXmx(obj.value("java_xmx").toInt());
    arg_instance.setJavaBinary(obj.value("java_binary").toString());
    arg_instance.setDir(arg_dir);
    arg_instance.setJavaArgs(JsonUtils::stringListFromValue(obj.value("java_args")));
    arg_instance.setFavorited(obj.value("favorited").toBool());

    arg_instance.readExtraMetadata(obj);
    return true;
}
