//---------------------------------------------------------------------------
// Filename: ModSearchQuery.h
// Author: Charles Bassani
// Description: What the mod browser searches for, as either API's request URL
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QStringList>

#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ModSearchQuery
{
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int PAGE_SIZE = 20;
    static constexpr int RETRIES = 3;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Modrinth's name for what is searched
    QString projectType() const;

    QString modrinthUrl() const;
    QString curseForgeUrl() const;

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QString searchText;
    FlavorInfo flavorInfo;
    QString gameVersion;
    QStringList categories;
    bool modpacks = false;
    bool client = false;        //Which side sideOnly means
    bool sideOnly = true;
    int offset = 0;
};
