//---------------------------------------------------------------------------
// Filename: PlayerPerfTests.h
// Author: Charles Bassani
// Description: Regression tests for UI-W2 incremental and async player
//              list updates
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerPerfTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void chatUpdatesDoNotRebuildPlayerList();
    void skinReadyUpdatesSingleRow();
    void onlineDeltaUpdatesIncrementally();
    void largeFileChangeReloadsOffUiThread();
    void serverSwitchingCancelsStaleRead();
};
