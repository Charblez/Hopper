//---------------------------------------------------------------------------
// Filename: AccountSignInTests.h
// Author: Charles Bassani
// Description: Signing in to Minecraft with a code, and every way it can fail,
//              against a local stand-in for the services
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class AccountSignInTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void cleanup();

    void signsIn();
    void signInFailures_data();
    void signInFailures();
    void codeExpires();
    void cancelStopsPolling();
    void withoutApplicationId();
};
