//---------------------------------------------------------------------------
// Filename: FakeAccount.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FakeAccount.h"
//---------------------------------------------------------------------------

#include "src/core/JsonSettingsHandler.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Token Store
//---------------------------------------------------------------------------
void MemoryTokenStore::load()
{
    if(available) emit loaded(token);
    else emit loadFailed("locked");
}

void MemoryTokenStore::save(const QString& newToken)
{
    if(available) token = newToken;
    else emit saveFailed("locked");
}

void MemoryTokenStore::clear()
{
    if(available) token.clear();
    else emit clearFailed("locked");
}

//---------------------------------------------------------------------------
// Account Run
//---------------------------------------------------------------------------
AccountRun::AccountRun(const FakeHttpServer& server, const QString& savedToken)
    : store(new MemoryTokenStore),
      account("app-id", fakeServices(server), store),
      ready(&account, &AccountManager::sessionReady),
      failed(&account, &AccountManager::sessionFailed)
{
    store->token = savedToken;
}

PlayerSession AccountRun::session() const
{
    return ready.last().first().value<PlayerSession>();
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
MinecraftAuthenticator::Services fakeServices(const FakeHttpServer& server)
{
    return {server.url(), server.url(), server.url(), server.url(), 10};
}

void serveAccount(FakeHttpServer& server)
{
    server.serve("/devicecode", R"({"device_code":"secret+device","user_code":"ABCD1234","expires_in":900,
        "interval":1,"verification_uri":"https://www.microsoft.com/link"})");
    server.serve("/token", R"({"access_token":"secret-microsoft","refresh_token":"secret-refresh","expires_in":3600})");
    server.serve("/user/authenticate", R"({"Token":"secret-user","DisplayClaims":{"xui":[{"uhs":"hash"}]}})");
    server.serve("/xsts/authorize", R"({"Token":"secret-xsts","DisplayClaims":{"xui":[{"uhs":"hash"}]}})");

    //The middle part says {"xuid":"2535"}
    server.serve("/authentication/login_with_xbox",
                 R"({"access_token":"secret.eyJ4dWlkIjoiMjUzNSJ9.sign","expires_in":86400})");
    server.serve("/entitlements/mcstore", R"({"items":[{"name":"product_minecraft"},{"name":"game_minecraft"}]})");

    //Not a real account's kind of id, so no skin is looked up
    server.serve("/minecraft/profile", R"({"id":"00000000000030008000000000000001","name":"Steve"})");
}

FakeHttpServer::Handler answer(int status, const QByteArray& body)
{
    return [status, body](const FakeHttpRequest&) { return FakeHttpReply{status, body}; };
}

QString profilePath()
{
    return JsonSettingsHandler::settingsFilePath("account");
}

void saveProfile()
{
    writeFile(profilePath(), R"({"name":"Steve","uuid":"00000000000030008000000000000001"})");
}
