//---------------------------------------------------------------------------
// Filename: ModBrowserReplies.h
// Author: Charles Bassani
// Description: Reads Modrinth and CurseForge replies into what the mod browser
//              shows
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QList>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include "ModHit.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QJsonObject;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ModSearchPage
{
    QList<ModHit> hits;
    int totalHits = 0;
};

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace ModBrowserReplies
{
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //argp_ok is required, and false on malformed replies
    ModSearchPage searchPage(const QByteArray& arg_data, const QString& arg_source, bool* argp_ok);
    QVariantMap modrinthDetails(const QByteArray& arg_data, bool* argp_ok);
    QVariantList modrinthCategories(const QByteArray& arg_data, const QString& arg_projectType, bool* argp_ok);
    QVariantList curseForgeCategories(const QByteArray& arg_data, bool* argp_ok);

    ModHit curseForgeHit(const QJsonObject& arg_mod);

    //"game-mechanics" -> "Game mechanics"
    QString displayName(const QString& arg_name);
}
