//---------------------------------------------------------------------------
// Filename: ServerListCriteria.h
// Author: Charles Bassani
// Description: Rules deciding which servers a list shows and in what
//              order
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

#include "../core/HomePageSettings.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace ServerListCriteria
{
    //Matches the filter text against the name, version and flavor
    bool accepts(const Server& arg_server, const QString& arg_filterText, bool arg_hideUnfavorited);

    //Favorites always come first; equal servers keep their order
    bool lessThan(const Server& arg_left,
                  const Server& arg_right,
                  HomePageSettings::eSortMode arg_mode,
                  HomePageSettings::eSortDirection arg_direction);
}
