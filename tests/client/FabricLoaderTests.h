//---------------------------------------------------------------------------
// Filename: FabricLoaderTests.h
// Author: Charles Bassani
// Description: Fabric's launch profile: picking a loader, keeping it, and
//              saying why there is none
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FabricLoaderTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Setup
    //-----------------------------------------------------------------------
    void cleanup();

    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void latestStableLoaderIsInstalledOnce();
    void chosenLoaderSkipsTheSearch();
    void failuresSayWhy_data();
    void failuresSayWhy();
    void unsafeVersionsAreRefused_data();
    void unsafeVersionsAreRefused();
    void cancelEndsQuietly();
};
