//---------------------------------------------------------------------------
// Filename: FakeAccount.h
// Author: Charles Bassani
// Description: A Microsoft account that owns Minecraft, and a token store
//              that only lives in memory
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QSignalSpy>

#include "src/account/AccountManager.h"
#include "src/account/TokenStore_Base.h"
#include "tests/support/FakeHttpServer.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class MemoryTokenStore : public TokenStore_Base
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void load() override;
    void save(const QString& token) override;
    void clear() override;

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QString token;
    bool available = true;
};

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
//One run of Hopper on a computer that may already hold a sign-in
struct AccountRun
{
    explicit AccountRun(const FakeHttpServer& server, const QString& savedToken = {});

    PlayerSession session() const;      //The last one that was ready

    MemoryTokenStore* store;
    AccountManager account;
    QSignalSpy ready;
    QSignalSpy failed;
};

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//Points at paths like /token on that server; a second lasts 10 ms
MinecraftAuthenticator::Services fakeServices(const FakeHttpServer& server);

//Every step of a sign-in succeeds: player "Steve", code "ABCD1234". Every
//token contains "secret".
void serveAccount(FakeHttpServer& server);

FakeHttpServer::Handler answer(int status, const QByteArray& body);

//Who Hopper remembers between runs; saving is as if Steve signed in earlier
QString profilePath();
void saveProfile();
