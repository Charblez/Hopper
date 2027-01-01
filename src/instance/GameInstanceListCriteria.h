//---------------------------------------------------------------------------
// Filename: GameInstanceListCriteria.h
// Author: Charles Bassani
// Description: Rules deciding which instances a list shows and in what
//              order
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

#include "../core/HomePageSettings.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class GameInstance;

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace GameInstanceListCriteria
{
    //Matches the filter text against the name, version and flavor
    bool accepts(const GameInstance& arg_instance, const QString& arg_filterText, bool arg_hideUnfavorited);

    //Favorites always come first; equal instances keep their order
    bool lessThan(const GameInstance& arg_left,
                  const GameInstance& arg_right,
                  HomePageSettings::eSortMode arg_mode,
                  HomePageSettings::eSortDirection arg_direction);
}
