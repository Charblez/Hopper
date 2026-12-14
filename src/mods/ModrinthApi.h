//---------------------------------------------------------------------------
// Filename: ModrinthApi.h
// Author: Charles Bassani
// Description: Shared Modrinth API constants, flavor mapping and the local
//              mod-metadata sidecar format
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QString>
#include <QStringList>

#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace ModrinthApi
{
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    constexpr auto BASE_URL = "https://api.modrinth.com/v2";

    //Source tag stored in the sidecar and exposed to QML
    constexpr auto SOURCE_NAME = "modrinth";

    //Sidecar in the content folder mapping managed jars to Modrinth projects,
    //so updates, conflicts and removal survive restarts and server exports
    constexpr auto SIDECAR_NAME = ".hopper_mods.json";

    //Disabled jars keep their name with this suffix so the server skips them
    constexpr auto DISABLED_SUFFIX = ".disabled";

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    inline QString url(const QString& arg_path)
    {
        return QString::fromLatin1(BASE_URL) + arg_path;
    }

    //Modrinth loader categories a flavor can run, empty when it has none
    inline QStringList loaderNames(const FlavorInfo& arg_info)
    {
        switch(arg_info.flavor)
        {
            case FlavorInfo::PAPER: return {"paper", "spigot", "bukkit"};
            case FlavorInfo::SPIGOT: return {"spigot", "bukkit"};
            case FlavorInfo::PURPUR: return {"purpur", "paper", "spigot", "bukkit"};
            case FlavorInfo::FABRIC: return {"fabric"};
            case FlavorInfo::FORGE: return {"forge"};
            case FlavorInfo::NEOFORGE: return {"neoforge"};
            case FlavorInfo::VANILLA:
            default: return {};
        }
    }

    //Modrinth project type searched for a flavor
    inline QString projectType(const FlavorInfo& arg_info)
    {
        return arg_info.loaderType() == FlavorInfo::eLoaderTypes::PLUGINS ? QStringLiteral("plugin")
                                                                          : QStringLiteral("mod");
    }

    //File name with any disabled suffix removed
    inline QString baseFileName(const QString& arg_fileName)
    {
        const QString suffix = QString::fromLatin1(DISABLED_SUFFIX);
        return arg_fileName.endsWith(suffix) ? arg_fileName.left(arg_fileName.size() - suffix.size())
                                             : arg_fileName;
    }

    inline QString sidecarPath(const QString& arg_contentDir)
    {
        return QDir(arg_contentDir).absoluteFilePath(QString::fromLatin1(SIDECAR_NAME));
    }

    inline QJsonObject readSidecar(const QString& arg_contentDir)
    {
        QFile file(sidecarPath(arg_contentDir));
        if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};

        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if(!doc.isObject()) return {};

        return doc.object().value("files").toObject();
    }

    inline bool writeSidecar(const QString& arg_contentDir, const QJsonObject& arg_files)
    {
        if(!QDir().mkpath(arg_contentDir)) return false;

        QJsonObject root;
        root["files"] = arg_files;

        QSaveFile file(sidecarPath(arg_contentDir));
        if(!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        return file.commit();
    }
}
