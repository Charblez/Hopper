//---------------------------------------------------------------------------
// Filename: InstalledMod.h
// Author: Charles Bassani
// Description: A jar in a content folder, described by the sidecar or its name
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QVariantMap>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QDir;
class QJsonObject;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct InstalledMod
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    static InstalledMod fromFile(const QDir& arg_dir, const QString& arg_fileName, const QJsonObject& arg_sidecar);

    QVariantMap toMap() const;

    //Display name without case or punctuation, to spot copies of one mod
    QString normalizedName() const;

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QString fileName;       //On disk, may end in .disabled
    QString baseFileName;   //.disabled stripped
    QString displayName;
    QString version;
    QString author;
    QString description;
    QString projectId;
    QString slug;
    QString iconUrl;
    QString source;         //"modrinth", "curseforge" or empty when unmatched
    QString websiteUrl;
    bool enabled = true;
    QString filePath;
    bool hasUpdate = false;
    QString latestVersionId;
    QString latestVersionName;
    QString conflictKey;
    bool conflict = false;
};
