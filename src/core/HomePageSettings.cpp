//---------------------------------------------------------------------------
// Filename: HomePageSettings.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "HomePageSettings.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
HomePageSettings::eCardSizes HomePageSettings::cardSize() const { return m_cardSize; }
HomePageSettings::eSortDirection HomePageSettings::sortDirection() const { return m_sortDirection; }
HomePageSettings::eSortMode HomePageSettings::sortMode() const { return m_sortMode; }

void HomePageSettings::setCardSize(const eCardSizes arg_size)
{
    if(arg_size != m_cardSize)
    {
        m_cardSize = arg_size;
        emit cardSizeChanged();
    }
}

void HomePageSettings::setSortDirection(const eSortDirection arg_direction)
{
    if(arg_direction != m_sortDirection)
    {
        m_sortDirection = arg_direction;
        emit sortDirectionChanged();
    }
}

void HomePageSettings::setSortMode(const eSortMode arg_mode)
{
    if(arg_mode != m_sortMode)
    {
        m_sortMode = arg_mode;
        emit sortModeChanged();
    }
}
