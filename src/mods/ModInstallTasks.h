//---------------------------------------------------------------------------
// Filename: ModInstallTasks.h
// Author: Charles Bassani
// Description: Steps of an install run, and how API replies turn into them
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ModDownloadTask
{
    QString source;
    QString projectId;
    QString versionId;
    QString fileName;
    QString url;
    QString sha512;           //Modrinth's integrity hash
    QString sha1;             //CurseForge's, or Modrinth's when no SHA-512
    QString name;
    QString version;
    QString slug;
    QString iconUrl;
    QString description;
    QString author;
    QString websiteUrl;
    QString replaceFileName;  //When updating, the old file removed on success
    QString destPath;         //Absolute target; empty means the content folder
    bool isPackArchive = false;

    //What the content folder's sidecar records about the installed file
    QJsonObject sidecarEntry() const;
};

struct ModResolveTask
{
    bool isProject = true;
    QString source;
    QString id;               //Project id, or version/file id when !isProject
    QString projectId;        //CurseForge file lookups need the mod id too
    QString title;            //Best-effort display name from the browser
    QString slug;
    QString iconUrl;
    QString description;
    QString author;
    QString websiteUrl;
    QString replaceFileName;
};

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace ModInstallTasks
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //A release is the version or file object that answers a resolve request;
    //argp_error is required, and set when there is nothing to install
    QJsonObject release(const QByteArray& arg_reply, const ModResolveTask& arg_task, QString* argp_error);
    ModDownloadTask download(const QJsonObject& arg_release, const ModResolveTask& arg_context, QString* argp_error);

    QString projectId(const QJsonObject& arg_release, const ModResolveTask& arg_context);

    //Only the dependencies the release can't run without
    QList<ModResolveTask> dependencies(const QJsonObject& arg_release, const QString& arg_source);
}
