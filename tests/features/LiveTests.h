//---------------------------------------------------------------------------
// Filename: LiveTests.h
// Author: Charles Bassani
// Description: Opt-in tests against the real flavor APIs and installers
//              (HOPPER_TEST_LIVE, HOPPER_TEST_LIVE_SPIGOT)
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class LiveTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void liveFlavors_data();
    void liveFlavors();
    void liveCommandData();
};
