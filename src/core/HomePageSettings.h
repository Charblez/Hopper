//---------------------------------------------------------------------------
// Filename: HomePageSettings.h
// Author: Charles Bassani
// Description: Container for home page settings
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class HomePageSettings : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(eCardSizes cardSize READ cardSize WRITE setCardSize NOTIFY cardSizeChanged)
    Q_PROPERTY(eSortDirection sortDirection READ sortDirection WRITE setSortDirection NOTIFY sortDirectionChanged)
    Q_PROPERTY(eSortMode sortMode READ sortMode WRITE setSortMode NOTIFY sortModeChanged)

public:
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum eCardSizes
    {
        SMALL = 175,
        MEDIUM = 250,
        LARGE = 325
    };
    Q_ENUM(eCardSizes)

    enum eSortDirection
    {
        ASCENDING = 0,
        DESCENDING
    };
    Q_ENUM(eSortDirection)

    enum eSortMode
    {
        ALPHABETICAL = 0,
        VERSION,
        FLAVOR
    };
    Q_ENUM(eSortMode)

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    eCardSizes cardSize() const;
    eSortDirection sortDirection() const;
    eSortMode sortMode() const;

    void setCardSize(const eCardSizes arg_size);
    void setSortDirection(const eSortDirection arg_direction);
    void setSortMode(const eSortMode arg_mode);

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    eCardSizes m_cardSize = MEDIUM;
    eSortDirection m_sortDirection = ASCENDING;
    eSortMode m_sortMode = ALPHABETICAL;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void cardSizeChanged();
    void sortDirectionChanged();
    void sortModeChanged();
};
