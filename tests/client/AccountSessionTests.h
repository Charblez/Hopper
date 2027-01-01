//---------------------------------------------------------------------------
// Filename: AccountSessionTests.h
// Author: Charles Bassani
// Description: Staying signed in: refreshing, playing offline, the credential
//              store and signing out
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class AccountSessionTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void cleanup();

    void reusesAndRefreshesTokens();
    void sharesOneRefresh();
    void expiredRefreshSignsOut();
    void offlineOnlyAfterSigningIn();
    void refusalIsNotOfflinePlay();
    void withoutCredentialStore();
    void lockedOrEmptyStore();
    void signOutForgetsEverything();
    void tokensStaySecret();
    void testPlayer();
};
