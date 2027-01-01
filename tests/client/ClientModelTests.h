//---------------------------------------------------------------------------
// Filename: ClientModelTests.h
// Author: Charles Bassani
// Description: The client object and the shared code that treats clients
//              and servers differently
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientModelTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void statusDecidesBusy();
    void fileLocations();
    void modpackSides();
    void curseForgeResourcePacks();
};
