//---------------------------------------------------------------------------
// Filename: AccountSessionTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "AccountSessionTests.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "tests/support/FakeAccount.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QStringList s_log;
}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void AccountSessionTests::cleanup()
{
    QFile::remove(profilePath());
}

void AccountSessionTests::reusesAndRefreshesTokens()
{
    FakeHttpServer server;
    serveAccount(server);
    saveProfile();
    AccountRun run(server, "secret-old");
    run.account.init();

    //Shown before anything was asked of the network
    QCOMPARE(run.account.state(), AccountManager::SIGNED_IN);
    QCOMPARE(run.account.playerName(), QString("Steve"));
    QVERIFY(server.requests.isEmpty());

    //A token that is about to run out is replaced, and a new name is kept
    server.serve("/authentication/login_with_xbox", R"({"access_token":"secret-short","expires_in":60})");
    server.serve("/minecraft/profile", R"({"id":"00000000000030008000000000000001","name":"Alex"})");
    run.account.requestSession();
    QTRY_COMPARE(run.ready.count(), 1);
    QCOMPARE(run.session().accessToken, QString("secret-short"));
    QVERIFY(server.requests.first().body.contains("refresh_token=secret-old"));
    QCOMPARE(run.store->token, QString("secret-refresh"));
    QCOMPARE(run.account.playerName(), QString("Alex"));
    QVERIFY(readFile(profilePath()).contains("Alex"));

    serveAccount(server);
    run.account.requestSession();
    QTRY_COMPARE(run.ready.count(), 2);
    QCOMPARE(server.count("/token"), 2);

    //This one lasts a day
    run.account.requestSession();
    QCOMPARE(run.ready.count(), 3);
    QCOMPARE(server.count("/token"), 2);
}

void AccountSessionTests::sharesOneRefresh()
{
    FakeHttpServer server;
    serveAccount(server);
    saveProfile();
    AccountRun run(server, "secret-old");
    run.account.init();
    run.account.requestSession();
    run.account.requestSession();
    QTRY_COMPARE(run.ready.count(), 1);
    QCOMPARE(server.count("/token"), 1);
}

void AccountSessionTests::expiredRefreshSignsOut()
{
    FakeHttpServer server;
    serveAccount(server);
    server.route("/token", answer(400, R"({"error":"invalid_grant"})"));
    saveProfile();
    AccountRun run(server, "secret-old");
    run.account.init();
    run.account.requestSession();
    QTRY_COMPARE(run.failed.count(), 1);
    QVERIFY(run.failed.first().first().toString().contains("Sign in again"));
    QCOMPARE(run.account.state(), AccountManager::SIGNED_OUT);
    QVERIFY(run.account.errorText().contains("Sign in again"));
    QVERIFY(run.store->token.isEmpty());
    QVERIFY(!QFile::exists(profilePath()));
}

void AccountSessionTests::offlineOnlyAfterSigningIn()
{
    FakeHttpServer server;
    serveAccount(server);
    const MinecraftAuthenticator::Services services = fakeServices(server);
    saveProfile();
    AccountRun run(server, "secret-old");
    run.account.init();
    server.close();
    run.account.requestSession();
    QTRY_COMPARE(run.ready.count(), 1);
    QVERIFY(run.session().offline);
    QCOMPARE(run.session().accessToken, QString("0"));
    QCOMPARE(run.session().name, QString("Steve"));
    QCOMPARE(run.session().uuid, QString("00000000000030008000000000000001"));
    QVERIFY(run.account.signedIn());

    //A service that is down counts too, and the replaced token is kept
    FakeHttpServer down;
    serveAccount(down);
    down.route("/xsts/authorize", answer(503, {}));
    AccountRun second(down, "secret-old");
    second.account.init();
    second.account.requestSession();
    QTRY_COMPARE(second.ready.count(), 1);
    QVERIFY(second.session().offline);
    QCOMPARE(second.store->token, QString("secret-refresh"));

    //Nobody signed in here
    QFile::remove(profilePath());
    auto* store = new MemoryTokenStore;
    AccountManager stranger("app-id", services, store);
    QSignalSpy ready(&stranger, &AccountManager::sessionReady);
    QSignalSpy failed(&stranger, &AccountManager::sessionFailed);
    stranger.init();
    stranger.requestSession();
    QCOMPARE(failed.count(), 1);
    stranger.signIn();
    QTRY_VERIFY(stranger.errorText().contains("connection"));
    QCOMPARE(stranger.state(), AccountManager::SIGNED_OUT);
    QCOMPARE(ready.count(), 0);
}

void AccountSessionTests::refusalIsNotOfflinePlay()
{
    FakeHttpServer server;
    serveAccount(server);
    server.serve("/entitlements/mcstore", R"({"items":[]})");
    saveProfile();
    AccountRun run(server, "secret-old");
    run.account.init();
    run.account.requestSession();
    QTRY_COMPARE(run.failed.count(), 1);
    QVERIFY(run.failed.first().first().toString().contains("doesn't own"));
    QCOMPARE(run.ready.count(), 0);
}

void AccountSessionTests::withoutCredentialStore()
{
    FakeHttpServer server;
    serveAccount(server);
    AccountRun run(server);
    run.store->available = false;
    run.account.signIn();
    QTRY_COMPARE(run.account.state(), AccountManager::SIGNED_IN);
    QVERIFY(run.account.errorText().contains("only until it closes"));
    QVERIFY(!QFile::exists(profilePath()));
    run.account.requestSession();
    QCOMPARE(run.ready.count(), 1);
}

void AccountSessionTests::lockedOrEmptyStore()
{
    FakeHttpServer server;
    serveAccount(server);
    saveProfile();
    AccountRun run(server, "secret-old");
    run.account.init();
    run.store->available = false;
    run.account.requestSession();
    QCOMPARE(run.failed.count(), 1);
    QVERIFY(run.account.signedIn());

    //Unlocking it is enough
    run.store->available = true;
    run.account.requestSession();
    QTRY_COMPARE(run.ready.count(), 1);

    //A name alone isn't a sign-in
    AccountRun emptied(server);
    emptied.account.init();
    emptied.account.requestSession();
    QCOMPARE(emptied.failed.count(), 1);
    QCOMPARE(emptied.account.state(), AccountManager::SIGNED_OUT);
}

void AccountSessionTests::signOutForgetsEverything()
{
    FakeHttpServer server;
    serveAccount(server);
    saveProfile();
    AccountRun run(server, "secret-old");
    run.account.init();
    run.account.requestSession();
    run.account.signOut();
    QCOMPARE(run.failed.count(), 1);
    QCOMPARE(run.account.state(), AccountManager::SIGNED_OUT);
    QVERIFY(run.account.playerName().isEmpty());
    QVERIFY(run.store->token.isEmpty());
    QVERIFY(!QFile::exists(profilePath()));
    QTest::qWait(100);
    QCOMPARE(run.ready.count(), 0);
    QVERIFY(run.store->token.isEmpty());
}

void AccountSessionTests::tokensStaySecret()
{
    s_log.clear();
    const QtMessageHandler previous = qInstallMessageHandler(
        [](QtMsgType, const QMessageLogContext&, const QString& message) { s_log.append(message); });
    const auto restore = qScopeGuard([previous]() { qInstallMessageHandler(previous); });

    FakeHttpServer server;
    serveAccount(server);
    AccountRun run(server);
    run.account.signIn();
    QTRY_COMPARE(run.account.state(), AccountManager::SIGNED_IN);
    const QJsonObject saved = QJsonDocument::fromJson(readFile(profilePath())).object();
    QCOMPARE(saved.keys(), QStringList({"name", "uuid"}));

    //Refused replies that repeat a token aren't logged either
    server.route("/token", answer(400, R"({"error":"invalid_grant","error_description":"secret-refresh"})"));
    AccountRun refused(server, "secret-old");
    refused.account.init();
    refused.account.requestSession();
    QTRY_COMPARE(refused.failed.count(), 1);

    const QString log = s_log.join('\n');
    QVERIFY(log.contains("/minecraft/profile"));
    QVERIFY2(!log.contains("secret"), qPrintable(log));
    QVERIFY(!refused.account.errorText().contains("secret"));
}

void AccountSessionTests::testPlayer()
{
    FakeHttpServer server;
    AccountRun run(server, "secret-old");
    run.account.useDeveloperAccount("Notch");
    if(!run.account.developerAccountAvailable())
    {
        QCOMPARE(run.account.state(), AccountManager::SIGNED_OUT);
        return;
    }

    QVERIFY(run.account.signedIn());
    run.account.requestSession();
    QCOMPARE(run.session().uuid, QString("b50ad385829d3141a2167e7d7539ba7f"));
    QCOMPARE(run.session().accessToken, QString("0"));
    QVERIFY(run.session().offline);
    QVERIFY(!QFile::exists(profilePath()));

    //Signing out of it leaves a real sign-in alone
    run.account.signOut();
    QCOMPARE(run.store->token, QString("secret-old"));

    for(const QString& name : {QString("ab"), QString("with space"), QString("seventeen_letters"), QString("Steve\n")})
    {
        run.account.useDeveloperAccount(name);
        QCOMPARE(run.account.state(), AccountManager::SIGNED_OUT);
        QVERIFY(!run.account.errorText().isEmpty());
    }
}
