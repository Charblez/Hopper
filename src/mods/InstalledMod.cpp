//---------------------------------------------------------------------------
// Filename: InstalledMod.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "InstalledMod.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QJsonObject>
#include <QRegularExpression>

#include "ModrinthApi.h"
#include "ModSidecar.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    void mf_deriveFromFileName(const QString& arg_base, QString* argp_name, QString* argp_version)
    {
        //"sodium-fabric-0.5.3+mc1.20.1.jar" becomes "Sodium fabric", "0.5.3+mc1.20.1"
        QString stem = arg_base;
        if(stem.endsWith(".jar", Qt::CaseInsensitive)) stem.chop(4);

        QString name = stem;
        QString version;

        //The first separator followed by a digit marks the version boundary
        static const QRegularExpression versionBoundary("[-_ +](?=\\d)");
        const QRegularExpressionMatch match = versionBoundary.match(stem);
        if(match.hasMatch())
        {
            name = stem.left(match.capturedStart());
            version = stem.mid(match.capturedEnd());
        }

        name.replace('_', ' ');
        name.replace('-', ' ');
        name = name.trimmed();
        if(!name.isEmpty()) name[0] = name[0].toUpper();

        if(argp_name) *argp_name = name.isEmpty() ? stem : name;
        if(argp_version) *argp_version = version;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
InstalledMod InstalledMod::fromFile(const QDir& arg_dir, const QString& arg_fileName, const QJsonObject& arg_sidecar)
{
    InstalledMod mod;
    mod.fileName = arg_fileName;
    mod.baseFileName = ModSidecar::baseFileName(arg_fileName);
    mod.enabled = mod.baseFileName == arg_fileName;
    mod.filePath = arg_dir.absoluteFilePath(arg_fileName);

    const QJsonObject meta = arg_sidecar.value(mod.baseFileName).toObject();
    if(!meta.isEmpty())
    {
        mod.projectId = meta.value("projectId").toString();
        mod.slug = meta.value("slug").toString();
        mod.displayName = meta.value("name").toString();
        mod.version = meta.value("version").toString();
        mod.author = meta.value("author").toString();
        mod.description = meta.value("description").toString();
        mod.iconUrl = meta.value("iconUrl").toString();
        mod.websiteUrl = meta.value("websiteUrl").toString();

        //Entries written before CurseForge support are Modrinth's
        mod.source = meta.value("source").toString();
        if(mod.source.isEmpty() && !mod.projectId.isEmpty())
            mod.source = QString::fromLatin1(ModrinthApi::SOURCE_NAME);
    }

    if(mod.displayName.isEmpty() || mod.version.isEmpty())
    {
        QString derivedName;
        QString derivedVersion;
        mf_deriveFromFileName(mod.baseFileName, &derivedName, &derivedVersion);
        if(mod.displayName.isEmpty()) mod.displayName = derivedName;
        if(mod.version.isEmpty()) mod.version = derivedVersion;
    }

    return mod;
}

QVariantMap InstalledMod::toMap() const
{
    QVariantMap map;
    map["fileName"] = fileName;
    map["baseFileName"] = baseFileName;
    map["displayName"] = displayName;
    map["version"] = version;
    map["author"] = author;
    map["description"] = description;
    map["projectId"] = projectId;
    map["slug"] = slug;
    map["iconUrl"] = iconUrl;
    map["enabled"] = enabled;
    map["filePath"] = filePath;
    map["hasUpdate"] = hasUpdate;
    map["latestVersionId"] = latestVersionId;
    map["latestVersionName"] = latestVersionName;
    map["conflict"] = conflict;
    map["source"] = source;
    map["websiteUrl"] = websiteUrl;
    return map;
}

QString InstalledMod::normalizedName() const
{
    static const QRegularExpression nonAlphaNumeric("[^a-z0-9]");
    QString normalized = displayName.toLower();
    normalized.remove(nonAlphaNumeric);
    return normalized;
}
