//---------------------------------------------------------------------------
// Filename: ModHit.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModHit.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QVariantMap ModHit::toMap() const
{
    QVariantMap map;
    map["projectId"] = projectId;
    map["slug"] = slug;
    map["title"] = title;
    map["description"] = description;
    map["author"] = author;
    map["iconUrl"] = iconUrl;
    map["downloads"] = downloads;
    map["categories"] = categories;
    map["source"] = source;
    map["websiteUrl"] = websiteUrl;
    map["downloadable"] = downloadable;
    return map;
}
