//---------------------------------------------------------------------------
// Filename: ModrinthApi.h
// Author: Charles Bassani
// Description: Shared Modrinth API constants, URLs and flavor mapping
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonObject>
#include <QString>
#include <QStringList>

#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QJsonArray;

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

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    QString url(const QString& arg_path);

    //Modrinth loader categories a flavor can run, empty when it has none
    QStringList loaderNames(const FlavorInfo& arg_info);

    //Modrinth project type searched for a flavor
    QString projectType(const FlavorInfo& arg_info);

    //Versions of a project compatible with the instance
    QString versionsUrl(const QString& arg_projectId, const FlavorInfo& arg_info, const QString& arg_gameVersion);

    //Newest version that has files, empty when there is none
    QJsonObject newestVersion(const QJsonArray& arg_versions);

    //Project page on the website
    QString projectUrl(const QString& arg_projectType, const QString& arg_slugOrId);
}
