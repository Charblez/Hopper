//---------------------------------------------------------------------------
// Filename: AccountSignInTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "AccountSignInTests.h"
//---------------------------------------------------------------------------

#include <QElapsedTimer>
#include <QFile>
#include <QtTest>

#include "tests/support/FakeAccount.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void AccountSignInTests::cleanup()
{
    QFile::remove(profilePath());
}

void AccountSignInTests::signsIn()
{
    FakeHttpServer server;
    serveAccount(server);
    const QList<FakeHttpReply> polls = {{400, R"({"error":"authorization_pending"})"},
                                        {400, R"({"error":"slow_down"})"}};
    QList<qint64> pollTimes;
    QElapsedTimer clock;
    clock.start();
    server.route("/token", [&](const FakeHttpRequest&) {
        pollTimes.append(clock.elapsed());
        if(pollTimes.size() <= polls.size()) return polls[pollTimes.size() - 1];
        return FakeHttpReply{200, R"({"access_token":"secret-microsoft","refresh_token":"secret-refresh"})"};
    });

    AccountRun run(server);
    QCOMPARE(run.account.state(), AccountManager::SIGNED_OUT);
    run.account.signIn();
    QCOMPARE(run.account.state(), AccountManager::REQUESTING_CODE);
    QTRY_COMPARE(run.account.state(), AccountManager::WAITING_FOR_USER);
    QCOMPARE(run.account.userCode(), QString("ABCD1234"));
    QTRY_COMPARE(run.account.state(), AccountManager::SIGNED_IN);

    //Slowing down adds five of the shortened seconds
    QCOMPARE(pollTimes.size(), 3);
    QVERIFY(pollTimes[2] - pollTimes[1] >= 50);

    QCOMPARE(run.account.playerName(), QString("Steve"));
    QCOMPARE(run.account.playerId(), QString("00000000000030008000000000000001"));
    QVERIFY(run.account.userCode().isEmpty());
    QCOMPARE(run.store->token, QString("secret-refresh"));

    //What each service was sent
    QHash<QString, FakeHttpRequest> sent;
    for(const FakeHttpRequest& request : std::as_const(server.requests)) sent.insert(request.path, request);
    QCOMPARE(sent["/devicecode"].body, QByteArray("client_id=app-id&scope=XboxLive.signin%20offline_access"));
    QCOMPARE(sent["/devicecode"].headers["content-type"], QByteArray("application/x-www-form-urlencoded"));
    QVERIFY(sent["/token"].body.contains("device_code=secret%2Bdevice"));
    QVERIFY(sent["/user/authenticate"].body.contains(R"("RpsTicket":"d=secret-microsoft")"));
    QVERIFY(sent["/xsts/authorize"].body.contains(R"("RelyingParty":"rp://api.minecraftservices.com/")"));
    QVERIFY(sent["/xsts/authorize"].body.contains(R"("UserTokens":["secret-user"])"));
    QCOMPARE(sent["/authentication/login_with_xbox"].body, QByteArray(R"({"identityToken":"XBL3.0 x=hash;secret-xsts"})"));
    QCOMPARE(sent["/minecraft/profile"].headers["authorization"], QByteArray("Bearer secret.eyJ4dWlkIjoiMjUzNSJ9.sign"));

    //A session needs no further requests
    const qsizetype requests = server.requests.size();
    run.account.requestSession();
    QCOMPARE(run.ready.count(), 1);
    QCOMPARE(run.session().accessToken, QString("secret.eyJ4dWlkIjoiMjUzNSJ9.sign"));
    QCOMPARE(run.session().xuid, QString("2535"));
    QCOMPARE(run.session().clientId, QString("app-id"));
    QVERIFY(!run.session().offline);
    QCOMPARE(server.requests.size(), requests);
}

void AccountSignInTests::signInFailures_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("message");

    const auto microsoft = [](const char* error, const char* message) {
        QTest::newRow(error) << "/token" << 400 << QByteArray(R"({"error":")") + error + "\"}" << message;
    };
    microsoft("authorization_declined", "declined");
    microsoft("expired_token", "expired");
    microsoft("bad_verification_code", "didn't recognize the code");
    microsoft("unauthorized_client", "(unauthorized_client)");

    const auto xbox = [](const char* code, const char* message) {
        QTest::newRow(code) << "/xsts/authorize" << 401 << QByteArray(R"({"XErr":)") + code + "}" << message;
    };
    xbox("2148916227", "banned");
    xbox("2148916233", "no Xbox account");
    xbox("2148916235", "country");
    xbox("2148916236", "adult verification");
    xbox("2148916237", "adult verification");
    xbox("2148916238", "Family");
    xbox("2148916262", "didn't accept");
    xbox("2148916999", "(2148916999)");

    QTest::newRow("app not approved") << "/authentication/login_with_xbox" << 403
        << QByteArray(R"({"errorMessage":"Invalid app registration, see https://aka.ms/AppRegInfo"})")
        << "Mojang hasn't approved Hopper";
    QTest::newRow("other refusal") << "/authentication/login_with_xbox" << 403 << QByteArray("{}") << "error (403)";
    QTest::newRow("not owned") << "/entitlements/mcstore" << 200 << QByteArray(R"({"items":[]})") << "doesn't own";
    QTest::newRow("only Bedrock") << "/entitlements/mcstore" << 200
        << QByteArray(R"({"items":[{"name":"product_minecraft_bedrock"}]})") << "doesn't own";
    QTest::newRow("no player name") << "/minecraft/profile" << 404 << QByteArray(R"({"error":"NOT_FOUND"})") << "no player name";
    QTest::newRow("not JSON") << "/user/authenticate" << 200 << QByteArray("<html>") << "doesn't understand";
    QTest::newRow("no code") << "/devicecode" << 200 << QByteArray("{}") << "doesn't understand";
    QTest::newRow("unsafe page") << "/devicecode" << 200
        << QByteArray(R"({"device_code":"a","user_code":"b","verification_uri":"file:///bin/sh"})") << "doesn't understand";
    QTest::newRow("unknown app") << "/devicecode" << 400 << QByteArray(R"({"error":"invalid_client"})") << "(invalid_client)";
}

void AccountSignInTests::signInFailures()
{
    QFETCH(QString, path);
    QFETCH(int, status);
    QFETCH(QByteArray, body);
    QFETCH(QString, message);

    FakeHttpServer server;
    serveAccount(server);
    server.route(path, answer(status, body));
    AccountRun run(server);
    run.account.signIn();
    QTRY_COMPARE(run.account.state(), AccountManager::SIGNED_OUT);
    QVERIFY2(run.account.errorText().contains(message), qPrintable(run.account.errorText()));
    QVERIFY(run.store->token.isEmpty());
    QVERIFY(!QFile::exists(profilePath()));

    //The next try starts clean
    serveAccount(server);
    run.account.signIn();
    QVERIFY(run.account.errorText().isEmpty());
    QTRY_COMPARE(run.account.state(), AccountManager::SIGNED_IN);
}

void AccountSignInTests::codeExpires()
{
    FakeHttpServer server;
    serveAccount(server);
    server.serve("/devicecode", R"({"device_code":"a","user_code":"b","expires_in":10,"interval":1,
        "verification_uri":"https://www.microsoft.com/link"})");
    server.route("/token", answer(400, R"({"error":"authorization_pending"})"));
    AccountRun run(server);
    run.account.signIn();
    QTRY_VERIFY(run.account.errorText().contains("expired"));
    QCOMPARE(run.account.state(), AccountManager::SIGNED_OUT);
}

void AccountSignInTests::cancelStopsPolling()
{
    FakeHttpServer server;
    serveAccount(server);
    server.route("/token", answer(400, R"({"error":"authorization_pending"})"));
    AccountRun run(server);
    run.account.signIn();
    QTRY_VERIFY(server.count("/token") >= 2);
    run.account.cancelSignIn();
    QCOMPARE(run.account.state(), AccountManager::SIGNED_OUT);
    QVERIFY(run.account.errorText().isEmpty());

    //One poll may already be on its way
    const int polls = server.count("/token");
    server.serve("/token", R"({"access_token":"secret-microsoft","refresh_token":"secret-refresh"})");
    QTest::qWait(100);
    QVERIFY(server.count("/token") <= polls + 1);
    QCOMPARE(run.account.state(), AccountManager::SIGNED_OUT);
    QCOMPARE(server.count("/user/authenticate"), 0);
}

void AccountSignInTests::withoutApplicationId()
{
    AccountManager account(QString(), {}, new MemoryTokenStore);
    QVERIFY(!account.available());
    account.signIn();
    QCOMPARE(account.state(), AccountManager::SIGNED_OUT);
    QVERIFY(account.errorText().contains("isn't set up"));
}
