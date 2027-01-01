//---------------------------------------------------------------------------
// Filename: ForgeLoaderTests.h
// Author: Charles Bassani
// Description: Installs made-up Forge and NeoForge loaders from a local maven
//              and checks every step their real installers would take
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ForgeLoaderTests : public QObject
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
    void installsOnceThenWorksOffline();
    void interruptedInstallContinues();
    void latestLoaderIsChosen_data();
    void latestLoaderIsChosen();
    void badInstallersAreRefused_data();
    void badInstallersAreRefused();
    void failuresSayWhy_data();
    void failuresSayWhy();
    void oldForgeIsRefused();
    void cancelStopsJava();
    void secondInstallWaitsAndReuses();
    void mainClassSpansLines();
    void tokensFollowTheInstallersRules_data();
    void tokensFollowTheInstallersRules();
    void realJavaRunsAStep();
};
