//---------------------------------------------------------------------------
// Filename: GameInstanceListCriteria.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "GameInstanceListCriteria.h"
//---------------------------------------------------------------------------

#include <QVersionNumber>

#include "../instance/GameInstance.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool GameInstanceListCriteria::accepts(const GameInstance& arg_instance, const QString& arg_filterText, bool arg_hideUnfavorited)
{
    if(arg_hideUnfavorited && !arg_instance.favorited()) return false;
    if(arg_filterText.isEmpty()) return true;

    return arg_instance.name().contains(arg_filterText, Qt::CaseInsensitive)
           || arg_instance.versionInfo().version.contains(arg_filterText, Qt::CaseInsensitive)
           || arg_instance.flavorInfo().flavorString().contains(arg_filterText, Qt::CaseInsensitive);
}

bool GameInstanceListCriteria::lessThan(const GameInstance& arg_left,
                                  const GameInstance& arg_right,
                                  HomePageSettings::eSortMode arg_mode,
                                  HomePageSettings::eSortDirection arg_direction)
{
    if(arg_left.favorited() != arg_right.favorited()) return arg_left.favorited();

    int comparison = 0;

    switch(arg_mode)
    {
        case HomePageSettings::ALPHABETICAL:
            comparison = QString::compare(arg_left.name(), arg_right.name(), Qt::CaseInsensitive);
            break;
        case HomePageSettings::VERSION:
            comparison = QVersionNumber::compare(
                QVersionNumber::fromString(arg_left.versionInfo().version),
                QVersionNumber::fromString(arg_right.versionInfo().version));
            break;
        case HomePageSettings::FLAVOR:
            comparison = static_cast<int>(arg_left.flavorInfo().flavor) - static_cast<int>(arg_right.flavorInfo().flavor);
            break;
        default: break;
    }

    if(comparison == 0) return false;

    return arg_direction == HomePageSettings::ASCENDING ? comparison < 0 : comparison > 0;
}
