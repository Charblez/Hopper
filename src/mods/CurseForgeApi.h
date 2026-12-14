//---------------------------------------------------------------------------
// Filename: CurseForgeApi.h
// Author: Charles Bassani
// Description: Shared CurseForge API constants, flavor mapping and the
//              authenticated requests it needs
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include "../flavor/FlavorInfo.h"
#include "../network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QIODevice;

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace CurseForgeApi
{
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    constexpr auto BASE_URL = "https://api.curseforge.com";

    //Source tag stored in the sidecar and exposed to QML
    constexpr auto SOURCE_NAME = "curseforge";

    constexpr int GAME_ID = 432;
    constexpr int CLASS_PLUGINS = 5;
    constexpr int CLASS_MODS = 6;
    constexpr int CLASS_MODPACKS = 4471;
    constexpr int RELATION_REQUIRED = 3;
    constexpr int HASH_SHA1 = 1;

    //Searches can't page past index + pageSize = 10000
    constexpr int MAX_RESULT_WINDOW = 10000;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    QString url(const QString& arg_path);
    bool hasApiKey();

    //Authenticated GET and JSON POST; the key is sent as a header only
    NetworkTicket* get(const QString& arg_url,
                       int arg_priority = NetworkTicket::ePriority::NORMAL);
    NetworkTicket* postJson(const QString& arg_url,
                            const QJsonObject& arg_body,
                            int arg_priority = NetworkTicket::ePriority::NORMAL);

    //modLoaderType for a flavor, 0 when it has none (plugins, vanilla)
    int modLoaderType(const FlavorInfo& arg_info);
    int classId(const FlavorInfo& arg_info, bool arg_modpacks);

    //Files of a mod compatible with the server; plugins skip the version
    //filter since Bukkit files rarely list exact game versions
    QString filesUrl(const QString& arg_modId, const FlavorInfo& arg_info, const QString& arg_gameVersion);

    //Unwraps {"data": ...}; argp_ok is false on malformed replies
    QJsonValue data(const QByteArray& arg_reply, bool* argp_ok);

    //Newest server-usable file, preferring releases over betas and alphas
    QJsonObject newestFile(const QJsonArray& arg_files);

    QString sha1(const QJsonObject& arg_file);
    QString projectUrl(const QJsonObject& arg_mod);
    QString fallbackProjectUrl(const QString& arg_modId);
    QString idString(const QJsonValue& arg_value);
}
