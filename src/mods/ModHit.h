//---------------------------------------------------------------------------
// Filename: ModHit.h
// Author: Charles Bassani
// Description: One project found by a mod browser search
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QVariantMap>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ModHit
{
    QString projectId;
    QString slug;
    QString title;
    QString description;
    QString author;
    QString iconUrl;
    qint64 downloads = 0;
    QString categories;
    QString source;
    QString websiteUrl;
    bool downloadable = true;   //False when a CurseForge author blocks third-party downloads

    QVariantMap toMap() const;
};
